#!/usr/bin/env python3
"""
Make every C++ class data member start with a single underscore (e.g. `name` -> `_name`).

Usage:
    python3 script/cleanup/fix_member_names.py [paths ...] [--dry-run] [--diff] [--check]
                                       [--include-structs] [--private-only]

With no paths, `src/` and `test/` under the repository root are processed. Directories are
searched recursively for .h/.hpp/.cpp/.cc/.mm files; directories named `ext` (third-party code)
are skipped, see --exclude-dir.

What is renamed:
  - non-static and static data members of every `class` (`struct` only with --include-structs,
    as structs are usually plain aggregates whose fields are accessed from everywhere)
  - names that already start with exactly one underscore are left alone; `m_foo`, `foo_`,
    `__foo` and `foo` all become `_foo`
  - constexpr members and ALL_CAPS constants are left alone

Where usages are rewritten (best-effort, text based - there is no libclang in this repo):
  - the declaration itself
  - the bodies, parameter lists and constructor initializer lists of member functions, both inline
    in the class and out-of-line as `Class::method(...)` in the header or its companion .cpp
  - `Class::member` qualified references (static members defined out of class)
  - `this->member`, and `other.member` / `other->member` where `other` is a parameter whose type
    names the same class (copy constructors, operator==, ...)

What is deliberately NOT rewritten, and reported as a warning instead:
  - a function that has a parameter or local variable with the same name as a member: that use is
    left alone, since it refers to the local (the member in a `member(param)` initializer IS renamed)
  - a member whose new name already exists in the class or its .cpp (collision) - it is skipped
  - public/protected members: they may be used from other files (`obj.member`) or from derived
    classes; the script lists possible external references but does not rewrite them
    (use --private-only to leave non-private members alone completely)

Comments, string/char literals and preprocessor lines are masked out before scanning, so they are
neither parsed nor modified (identifiers inside comments are NOT renamed).

Known limitations (acceptable for a best-effort tool - review the diff and build afterwards):
  - macros in a class body that end without a `;` (other than Q_OBJECT-style Qt macros) swallow
    the following declaration, so that member is missed
  - a member function with the same name as a local of a *different* class is not confused, but
    `a * name)` style expressions are seen as possible local declarations and reported as shadowing
  - raw strings with unusual delimiters, and members of classes declared inside function bodies
    that are used through lambdas defined elsewhere, are not handled
"""

from __future__ import annotations

import argparse
import difflib
import re
import sys
from dataclasses import dataclass
from pathlib import Path

HEADER_EXTS = {".h", ".hpp", ".hh"}
SOURCE_EXTS = {".cpp", ".cc", ".cxx", ".mm"}

KEYWORDS = {
    "return", "delete", "new", "case", "throw", "else", "goto", "sizeof", "typeof", "and", "or", "not",
    "co_return", "co_yield", "co_await", "const", "constexpr", "static", "unsigned", "signed", "mutable",
    "volatile", "auto", "override", "final", "noexcept", "virtual", "explicit", "inline",
}

LABEL_RE = re.compile(r"\s*(?:(public|private|protected|signals|slots|Q_SIGNALS|Q_SLOTS)(?:\s+(?:slots|Q_SLOTS))?)\s*:(?!:)")
QT_MACRO_RE = re.compile(r"\s*Q_[A-Z_]+(?:\s*\([^)]*\))?")
CLASS_HEAD_RE = re.compile(r"\b(class|struct)\s+((?:[A-Za-z_]\w*\s+)*?)([A-Za-z_]\w*)\s*(?:final\s*)?(?::(?!:)[^;{}]*)?\{")
NON_MEMBER_START_RE = re.compile(r"\s*(?:using|typedef|friend|template|static_assert|enum|class|struct|union|namespace|extern|return)\b")
NESTED_TYPE_RE = re.compile(r"\s*(?:template\s*<[^>]*>\s*)?(?:class|struct|union|enum|namespace)\b")
OPERATOR_RE = re.compile(r"operator\s*(?:\(\s*\)|[^\s(]+)")
IDENT_RE = re.compile(r"(?<!\w)([A-Za-z_]\w*)")


# --------------------------------------------------------------------------------------------
# text helpers
# --------------------------------------------------------------------------------------------
def mask(text: str) -> str:
    """Blank out comments, string/char literals and preprocessor lines, keeping offsets and newlines."""
    out = list(text)
    n = len(text)

    def blank(a: int, b: int) -> None:
        for k in range(a, b):
            if out[k] != "\n":
                out[k] = " "

    i = 0
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            blank(i, j)
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            blank(i, j)
            i = j
        elif c == "#" and text[text.rfind("\n", 0, i) + 1 : i].strip() == "":
            j = i
            while True:
                e = text.find("\n", j)
                if e < 0:
                    e = n
                    break
                if text[e - 1] == "\\":
                    j = e + 1
                    continue
                break
            blank(i, e)
            i = e
        elif c == '"':
            if i > 0 and text[i - 1] == "R":  # raw string R"delim( ... )delim"
                m = re.compile(r'"([^()\\\s]{0,16})\(').match(text, i)
                if m:
                    end = text.find(")" + m.group(1) + '"', m.end())
                    j = n if end < 0 else end + len(m.group(1)) + 2
                    blank(i, j)
                    i = j
                    continue
            j = i + 1
            while j < n and text[j] != '"' and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            blank(i, min(j + 1, n))
            i = j + 1
        elif c == "'":
            if 0 < i < n - 1 and text[i - 1] in "0123456789abcdefABCDEF" and text[i + 1] in "0123456789abcdefABCDEF":
                i += 1  # digit separator such as 1'000
                continue
            j = i + 1
            while j < n and text[j] != "'" and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            blank(i, min(j + 1, n))
            i = j + 1
        else:
            i += 1
    return "".join(out)


def match(text: str, i: int) -> int:
    """Index of the bracket closing the one at text[i], or -1."""
    o = text[i]
    c = {"(": ")", "[": "]", "{": "}"}[o]
    depth = 0
    for j in range(i, len(text)):
        ch = text[j]
        if ch == o:
            depth += 1
        elif ch == c:
            depth -= 1
            if depth == 0:
                return j
    return -1


def blank_templates(s: str) -> str:
    """Replace <...> template argument lists with spaces (same length)."""
    pat = re.compile(r"<[^<>;(){}=]*>")
    while True:
        new = pat.sub(lambda m: " " * len(m.group()), s)
        if new == s:
            return s
        s = new


def blank_operators(s: str) -> str:
    """operator() / operator== ... -> 'operator' + spaces (same length) so their symbols don't confuse scans."""
    return OPERATOR_RE.sub(lambda m: "operator" + " " * (len(m.group()) - 8), s)


def split_top_level_commas(s: str) -> list[tuple[int, int]]:
    """Ranges of s separated by commas that are not nested in (), [] or {}."""
    ranges, depth, start = [], 0, 0
    for i, ch in enumerate(s):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "," and depth == 0:
            ranges.append((start, i))
            start = i + 1
    ranges.append((start, len(s)))
    return ranges


def is_function_head(prefix: str) -> tuple[bool, int]:
    """(True, index of the parameter list's '(') if the statement prefix looks like a function."""
    p = blank_templates(blank_operators(prefix))
    lp = p.find("(")
    eq = p.find("=")
    if lp != -1 and (eq == -1 or lp < eq):
        return True, lp
    return False, -1


def find_body(masked: str, j: int, hi: int) -> tuple[int, int] | None:
    """From just after a parameter list: (body '{' index, body '}' index), or None for a declaration."""
    init_list = False
    while j < hi:
        c = masked[j]
        if c in "([":
            j = match(masked, j) + 1
            if j <= 0:
                return None
            continue
        if c == ";" or c == "=":
            return None
        if c == ":" and masked[j - 1] != ":" and masked[j + 1] != ":":
            init_list = True
        elif c == "{":
            k = j - 1
            while k > 0 and masked[k].isspace():
                k -= 1
            if init_list and (masked[k].isalnum() or masked[k] in "_>"):
                j = match(masked, j) + 1  # brace initializer of a member/base, not the body
                continue
            end = match(masked, j)
            return (j, end) if end != -1 else None
        j += 1
    return None


# --------------------------------------------------------------------------------------------
# class parsing
# --------------------------------------------------------------------------------------------
@dataclass
class Member:
    name: str
    start: int
    end: int
    access: str


@dataclass
class ClassInfo:
    name: str
    kind: str
    body_lo: int
    body_hi: int
    members: list[Member]
    inline_funcs: list[int]  # offsets of the '(' opening each inline function's parameter list


def new_member_name(old: str) -> str | None:
    """The corrected name, or None if `old` is already fine (or can't be fixed)."""
    if re.fullmatch(r"_[^_\W]\w*", old):
        return None
    n = old[2:] if old.startswith("m_") else old
    n = n.strip("_")
    return "_" + n if n else None


def classify_member(masked: str, s0: int, e: int, access: str, out: list[Member]) -> None:
    stmt = masked[s0:e]
    if not stmt.strip() or NON_MEMBER_START_RE.match(stmt):
        return
    stmt = re.sub(r"\[\[.*?\]\]", lambda m: " " * len(m.group()), stmt)  # attributes
    blanked = blank_templates(blank_operators(stmt))
    if is_function_head(blanked)[0]:
        return
    pieces = split_top_level_commas(blanked)
    if re.search(r"\b(?:constexpr|constinit)\b", blanked[: pieces[0][1]]):
        return
    for idx, (a, b) in enumerate(pieces):
        piece = blanked[a:b]
        cut = re.search(r"=|\{|\[|(?<!:):(?!:)", piece)
        head = piece[: cut.start()] if cut else piece
        m = re.search(r"([A-Za-z_]\w*)\s*$", head)
        if not m:
            continue
        name = m.group(1)
        if idx == 0 and not re.search(r"\w", head[: m.start()]):
            return  # no type before the name - not a declaration
        if name in KEYWORDS or re.fullmatch(r"[A-Z0-9_]+", name):
            continue
        out.append(Member(name, s0 + a + m.start(1), s0 + a + m.end(1), access))


def parse_class_body(masked: str, lo: int, hi: int, kind: str) -> tuple[list[Member], list[int]]:
    access = "public" if kind == "struct" else "private"
    members: list[Member] = []
    funcs: list[int] = []
    i = start = lo
    ignore = False

    def strip(s0: int, e: int) -> int:
        nonlocal access
        while True:
            m = LABEL_RE.match(masked, s0, e)
            if m:
                label = m.group(1)
                if label in ("signals", "Q_SIGNALS"):
                    access = "public"
                elif label not in ("slots", "Q_SLOTS"):
                    access = label
                s0 = m.end()
                continue
            m = QT_MACRO_RE.match(masked, s0, e)
            if m:
                s0 = m.end()
                continue
            return s0

    while i < hi:
        c = masked[i]
        if c in "([":
            end = match(masked, i)
            i = (end if end != -1 else i) + 1
            continue
        if c == ";":
            s0 = strip(start, i)
            if not ignore:
                classify_member(masked, s0, i, access, members)
            ignore = False
            i += 1
            start = i
            continue
        if c == "{":
            s0 = strip(start, i)
            prefix = masked[s0:i]
            is_func, lp = is_function_head(prefix)
            if is_func:
                funcs.append(s0 + lp)
                rparen = match(masked, s0 + lp)
                body = find_body(masked, rparen + 1, hi) if rparen != -1 else None
                if body is None:
                    i = masked.find(";", i) + 1 or hi
                else:
                    i = body[1] + 1
                    while i < hi and masked[i].isspace():
                        i += 1
                    if i < hi and masked[i] == ";":
                        i += 1
                start = i
                ignore = False
                continue
            end = match(masked, i)
            end = hi if end == -1 else end
            if NESTED_TYPE_RE.match(prefix):
                ignore = True  # nested type - its own members are found by the file-wide class scan
            i = end + 1  # otherwise an initializer: the statement continues to its ';'
            continue
        i += 1
    return members, funcs


def find_classes(masked: str, include_structs: bool) -> list[ClassInfo]:
    classes = []
    for m in CLASS_HEAD_RE.finditer(masked):
        kind = m.group(1)
        if masked[: m.start()].rstrip().endswith("enum"):
            continue
        if kind == "struct" and not include_structs:
            continue
        open_idx = m.end() - 1
        close_idx = match(masked, open_idx)
        if close_idx == -1:
            continue
        members, funcs = parse_class_body(masked, open_idx + 1, close_idx, kind)
        classes.append(ClassInfo(m.group(3), kind, open_idx + 1, close_idx, members, funcs))
    return classes


# --------------------------------------------------------------------------------------------
# renaming inside member functions
# --------------------------------------------------------------------------------------------
Edit = tuple[int, int, str]


def local_declares(body: str, name: str) -> bool:
    pat = re.compile(
        r"(?:[;{(]|^)\s*(?:(?:const|static|constexpr)\s+)*([A-Za-z_][\w:]*)(?:<[^;{}]*?>)?(?:\s*[*&]+\s*|\s+)(?:const\s+)?"
        + re.escape(name)
        + r"\s*(?:=|;|\{|:|,|\))"
    )
    return any(m.group(1) not in KEYWORDS for m in pat.finditer(body))


def rename_in_function(masked: str, params_open: int, cls: str, renames: dict[str, str], edits: list[Edit], warnings: list[str], where: str) -> None:
    params_close = match(masked, params_open)
    if params_close == -1:
        return
    body = find_body(masked, params_close + 1, len(masked))
    if body is None:
        return
    body_open, body_end = body

    # parameters: names that shadow members, and parameters of the same class type
    params = blank_templates(masked[params_open + 1 : params_close])
    shadowed: set[str] = set()
    same_class_vars: set[str] = {"this"}
    for a, b in split_top_level_commas(params):
        piece = params[a:b].split("=")[0]
        m = re.search(r"([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*$", piece)
        if not m:
            continue
        shadowed.add(m.group(1))
        if re.search(r"\b" + re.escape(cls) + r"\b", piece[: m.start()]):
            same_class_vars.add(m.group(1))

    body_text = masked[body_open : body_end + 1]
    for name in renames:
        if name not in shadowed and local_declares(body_text, name):
            shadowed.add(name)
    for name in renames:
        if name in shadowed:
            warnings.append(f"{where}: parameter or local '{name}' shadows the member of the same name - uses inside were left unchanged, check by hand")

    def scan(seg_lo: int, seg_hi: int, init_list: bool) -> None:
        depth = 0
        for m in re.finditer(r"[({\[\])}]|(?<!\w)[A-Za-z_]\w*", masked[seg_lo:seg_hi]):
            tok = m.group()
            if tok in "({[":
                depth += 1
                continue
            if tok in ")}]":
                depth -= 1
                continue
            name = tok
            if name not in renames:
                continue
            start = seg_lo + m.start()
            end = seg_lo + m.end()
            before = masked[seg_lo:start].rstrip()
            after = masked[end:seg_hi].lstrip()
            if before.endswith("::"):
                continue
            is_init_target = init_list and depth == 0 and after[:1] in ("(", "{")
            if before.endswith(".") or before.endswith("->"):
                obj = re.search(r"([A-Za-z_]\w*)\s*$", before[: -1 if before.endswith(".") else -2])
                if not obj or obj.group(1) not in same_class_vars:
                    continue
            elif name in shadowed and not is_init_target:
                continue
            edits.append((start, end, renames[name]))

    scan(params_close + 1, body_open, True)
    scan(body_open, body_end + 1, False)


# --------------------------------------------------------------------------------------------
# driver
# --------------------------------------------------------------------------------------------
class Project:
    def __init__(self, include_structs: bool, private_only: bool) -> None:
        self.include_structs = include_structs
        self.private_only = private_only
        self.text: dict[Path, str] = {}
        self.masked: dict[Path, str] = {}
        self.edits: dict[Path, list[Edit]] = {}
        self.warnings: list[str] = []
        self.report: list[str] = []
        self.rename_count = 0

    def load(self, path: Path) -> str:
        if path not in self.text:
            self.text[path] = path.read_text(encoding="utf-8", errors="surrogateescape")
            self.masked[path] = mask(self.text[path])
        return self.masked[path]

    def process(self, path: Path, all_files: list[Path]) -> None:
        masked = self.load(path)
        classes = find_classes(masked, self.include_structs)
        if not classes:
            return
        companions = [path]
        if path.suffix in HEADER_EXTS:
            companions += [path.with_suffix(e) for e in SOURCE_EXTS if path.with_suffix(e).exists()]

        for cls in classes:
            renames = self.plan(path, cls, companions)
            if not renames:
                continue
            file_edits = self.edits.setdefault(path, [])
            for mem in cls.members:
                if mem.name in renames:
                    file_edits.append((mem.start, mem.end, renames[mem.name]))
            for lp in cls.inline_funcs:
                rename_in_function(masked, lp, cls.name, renames, file_edits, self.warnings, f"{path}: {cls.name} (inline)")
            for comp in companions:
                cmasked = self.load(comp)
                cedits = self.edits.setdefault(comp, [])
                for m in re.finditer(r"\b" + re.escape(cls.name) + r"(?:<[^<>]*>)?\s*::\s*(~?[A-Za-z_]\w*|operator\s*(?:\(\s*\)|[^\s(]+))\s*\(", cmasked):
                    rename_in_function(cmasked, m.end() - 1, cls.name, renames, cedits, self.warnings, f"{comp}: {cls.name}::{m.group(1)}")
                for old, new in renames.items():
                    for m in re.finditer(r"\b" + re.escape(cls.name) + r"\s*::\s*(" + re.escape(old) + r")\b(?!\s*\()", cmasked):
                        cedits.append((m.start(1), m.end(1), new))
            self.check_external_references(path, cls, renames, companions, all_files)

    def plan(self, path: Path, cls: ClassInfo, companions: list[Path]) -> dict[str, str]:
        renames: dict[str, str] = {}
        taken: set[str] = set()
        body = self.masked[path][cls.body_lo : cls.body_hi]
        for mem in cls.members:
            new = new_member_name(mem.name)
            if new is None:
                continue
            if self.private_only and mem.access != "private":
                self.warnings.append(f"{path}: {cls.name}::{mem.name} is {mem.access} - skipped (--private-only)")
                continue
            pat = re.compile(r"(?<!\w)" + re.escape(new) + r"(?!\w)")
            clash = pat.search(body) or any(pat.search(self.load(c)) for c in companions if c != path)
            if clash or new in taken:
                self.warnings.append(f"{path}: {cls.name}::{mem.name} -> {new} skipped, '{new}' already exists")
                continue
            taken.add(new)
            renames[mem.name] = new
            self.rename_count += 1
            self.report.append(f"{path}: {cls.name}: {mem.name} -> {new}")
        return renames

    def check_external_references(self, path: Path, cls: ClassInfo, renames: dict[str, str], companions: list[Path], all_files: list[Path]) -> None:
        for mem in cls.members:
            if mem.name not in renames or mem.access == "private":
                continue
            pat = re.compile(r"(?:\.|->)\s*" + re.escape(mem.name) + r"\b")
            hits = []
            for other in all_files:
                if other in companions:
                    continue
                n = len(pat.findall(self.load(other)))
                if n:
                    hits.append(f"{other} ({n})")
            note = "possible external references: " + ", ".join(hits) if hits else "protected/public - derived classes may use it"
            self.warnings.append(f"{path}: {cls.name}::{mem.name} is {mem.access}; {note} - NOT rewritten there")

    def apply(self, dry_run: bool, show_diff: bool) -> int:
        changed = 0
        for path, edits in sorted(self.edits.items()):
            uniq = sorted(set(edits))
            ok = True
            for a, b in zip(uniq, uniq[1:]):
                if b[0] < a[1]:
                    self.warnings.append(f"{path}: overlapping edits at offsets {a[0]} and {b[0]} - file left unchanged")
                    ok = False
                    break
            if not ok or not uniq:
                continue
            old = self.text[path]
            parts, pos = [], 0
            for s, e, new in uniq:
                parts.append(old[pos:s])
                parts.append(new)
                pos = e
            parts.append(old[pos:])
            new_text = "".join(parts)
            if new_text == old:
                continue
            changed += 1
            if show_diff:
                sys.stdout.writelines(difflib.unified_diff(old.splitlines(True), new_text.splitlines(True), f"a/{path}", f"b/{path}"))
            if not dry_run:
                path.write_text(new_text, encoding="utf-8", errors="surrogateescape")
        return changed


def collect(paths: list[Path], excluded_dirs: set[str]) -> list[Path]:
    exts = HEADER_EXTS | SOURCE_EXTS
    files: list[Path] = []
    for p in paths:
        if p.is_dir():
            files += [f for f in p.rglob("*") if f.suffix in exts and f.is_file() and not (set(f.relative_to(p).parts[:-1]) & excluded_dirs)]
        elif p.suffix in exts and p.is_file():
            files.append(p)
        else:
            print(f"skipping {p}: not a directory or C++ source file", file=sys.stderr)
    return sorted(set(files))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("paths", nargs="*", type=Path, help="files/directories (default: src and test)")
    ap.add_argument("--dry-run", action="store_true", help="report only, do not write files")
    ap.add_argument("--diff", action="store_true", help="print a unified diff of the changes")
    ap.add_argument("--check", action="store_true", help="dry run; exit status 1 if any member needs renaming")
    ap.add_argument("--include-structs", action="store_true", help="also process struct members")
    ap.add_argument("--exclude-dir", action="append", default=["ext"], metavar="NAME",
                    help="directory name to skip anywhere below the given paths (default: ext = third-party code); repeatable")
    ap.add_argument("--private-only", action="store_true", help="skip public/protected members")
    args = ap.parse_args()

    root = Path(__file__).resolve().parent.parent.parent
    paths = args.paths or [root / "src", root / "test"]
    excluded = set(args.exclude_dir)
    files = collect(paths, excluded)
    if not files:
        print("no C++ files found", file=sys.stderr)
        return 2

    project = Project(args.include_structs, args.private_only)
    # external-reference search covers the whole tree, not just the paths given
    all_files = sorted(set(files) | set(collect([root / "src", root / "test"], excluded))) if (root / "src").exists() else files
    for f in files:
        project.process(f, all_files)

    dry = args.dry_run or args.check
    changed = project.apply(dry, args.diff)

    for line in project.report:
        print(line)
    for w in project.warnings:
        print(f"WARNING: {w}", file=sys.stderr)
    verb = "would rename" if dry else "renamed"
    print(f"\n{verb} {project.rename_count} member(s) in {changed} file(s); {len(project.warnings)} warning(s)")
    if args.check and project.rename_count:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
