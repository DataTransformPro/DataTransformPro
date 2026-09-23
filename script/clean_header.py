#!/usr/bin/env python3
"""
Move inline C++ class member function bodies out of a header file into its
companion .cpp file, leaving only declarations behind.

Usage:
    python3 clean_header.py path/to/Foo.h [--dry-run]

The companion .cpp file is assumed to live next to the header, with the same
base name (Foo.h -> Foo.cpp). If it doesn't exist yet, it is created with an
#include of the header.

This is a best-effort text-based transformation, not a full C++ parser. It
deliberately leaves the following untouched (and prints a warning for each
one it decides not to move):

  - template member functions, and members of template classes/structs
    (their definitions must stay visible to every translation unit)
  - constexpr / consteval functions (same reason)
  - friend functions defined inline
  - anything inside an anonymous namespace
  - anything it can't confidently parse (rare signatures it can't split
    into return-type / name / parameter-list / trailing-qualifiers)

Free functions (not members of a class/struct) are never touched, since the
tool only deals with "method implementations".

Comments and string/char literals are masked out before any brace/paren
counting happens, so braces or parens inside comments or string literals
never confuse the scanner. Doc comments directly attached to a moved
function are left behind in the header, attached to the now-bare
declaration.

Known limitations (acceptable for a best-effort cleanup tool):
  - raw string literals (R"(...)") are not specially handled
  - default-argument / parameter-splitting depth tracking treats '<' and
    '>' as brackets, which can misfire on a default value that contains a
    real less-than/greater-than comparison (extremely rare in practice)
  - multi-line function bodies are dedented and re-indented by 4 spaces;
    run clang-format afterwards if you want your project's exact style
"""

from __future__ import annotations

import argparse
import re
import sys
import textwrap
from pathlib import Path


# ---------------------------------------------------------------------------
# Source masking: turn comments and string/char literal contents into spaces
# so that brace/paren/colon scanning never trips over them. The result is
# always the same length as the input, so offsets line up 1:1.
# ---------------------------------------------------------------------------

def mask_source(text: str) -> str:
    out = list(text)
    n = len(text)
    i = 0
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = i
            while j < n and text[j] != "\n":
                out[j] = " "
                j += 1
            i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = i
            out[j] = " "
            out[j + 1] = " "
            j += 2
            while j + 1 < n and not (text[j] == "*" and text[j + 1] == "/"):
                if text[j] != "\n":
                    out[j] = " "
                j += 1
            if j + 1 < n:
                out[j] = " "
                out[j + 1] = " "
                j += 2
            i = j
        elif c == '"':
            j = i
            out[j] = " "
            j += 1
            while j < n and text[j] != '"':
                if text[j] == "\\" and j + 1 < n:
                    if text[j] != "\n":
                        out[j] = " "
                    j += 1
                    if text[j] != "\n":
                        out[j] = " "
                    j += 1
                    continue
                if text[j] != "\n":
                    out[j] = " "
                j += 1
            if j < n:
                out[j] = " "
                j += 1
            i = j
        elif c == "'":
            j = i
            out[j] = " "
            j += 1
            while j < n and text[j] != "'":
                if text[j] == "\\" and j + 1 < n:
                    out[j] = " "
                    j += 1
                    out[j] = " "
                    j += 1
                    continue
                out[j] = " "
                j += 1
            if j < n:
                out[j] = " "
                j += 1
            i = j
        else:
            i += 1
    return "".join(out)


CLASS_RE = re.compile(r"^(class|struct)\s+(?P<name>\w+)")
NAMESPACE_RE = re.compile(r"^namespace(?:\s+(?P<name>[\w:]+))?\s*$")


def strip_template_prefix(text: str) -> tuple[str, bool]:
    """Strip a leading 'template <...>' (if any). Returns (remainder, was_template)."""
    stripped = text.lstrip()
    m = re.match(r"template\s*<", stripped)
    if not m:
        return text, False
    depth = 0
    i = m.end() - 1
    while i < len(stripped):
        if stripped[i] == "<":
            depth += 1
        elif stripped[i] == ">":
            depth -= 1
            if depth == 0:
                return stripped[i + 1:].lstrip(), True
        i += 1
    # unbalanced angle brackets -- bail out conservatively (treat as template
    # so the caller skips it rather than risking a bad move).
    return text, True


def looks_like_function(text: str) -> bool:
    if not text:
        return False
    if re.match(r"^(class|struct|enum|union|namespace|typedef|using)\b", text):
        return False
    return "(" in text


def find_matching_brace(masked: str, open_index: int) -> int:
    depth = 0
    for j in range(open_index, len(masked)):
        if masked[j] == "{":
            depth += 1
        elif masked[j] == "}":
            depth -= 1
            if depth == 0:
                return j
    raise ValueError("unbalanced braces in header")


def parens_balance(text: str) -> int:
    return text.count("(") - text.count(")")


# ---------------------------------------------------------------------------
# Scanning: walk the header once, tracking a stack of enclosing
# class/struct/namespace/other scopes, and collect candidate member
# functions with inline bodies.
# ---------------------------------------------------------------------------

class Candidate:
    def __init__(self, real_start, body_start, body_end,
                 signature_original, signature_masked, body_original,
                 class_chain, ns_chain):
        self.real_start = real_start
        self.body_start = body_start
        self.body_end = body_end
        self.signature_original = signature_original
        self.signature_masked = signature_masked
        self.body_original = body_original
        self.class_chain = class_chain
        self.ns_chain = ns_chain
        self.skip_output = False
        self.header_decl = None


def scan(original: str, masked: str):
    candidates: list[Candidate] = []
    warnings: list[str] = []

    scope_stack: list[dict] = []
    pending_start = 0
    i = 0
    n = len(original)

    while i < n:
        c = masked[i]

        if c == "{":
            seg_masked = masked[pending_start:i]

            if parens_balance(seg_masked) != 0:
                # We're inside an unfinished parenthesised expression (e.g. a
                # lambda used as a default argument). This brace belongs to
                # that nested construct, not a new scope of ours -- skip over
                # it without resetting pending_start.
                close = find_matching_brace(masked, i)
                i = close + 1
                continue

            seg_stripped = seg_masked.strip()
            remainder, is_tmpl = strip_template_prefix(seg_stripped)

            cls_match = CLASS_RE.match(remainder)
            ns_match = None if cls_match else NAMESPACE_RE.match(remainder)

            if cls_match:
                parent_class_frames = [f for f in scope_stack if f["kind"] in ("class", "struct")]
                parent_is_template = parent_class_frames[-1]["is_template"] if parent_class_frames else False
                scope_stack.append({
                    "kind": "class",
                    "name": cls_match.group("name"),
                    "is_template": is_tmpl or parent_is_template,
                })
                pending_start = i + 1
                i += 1
                continue

            if ns_match:
                scope_stack.append({
                    "kind": "namespace",
                    "name": ns_match.group("name"),
                    "is_template": False,
                })
                pending_start = i + 1
                i += 1
                continue

            top = scope_stack[-1] if scope_stack else None
            if top and top["kind"] in ("class", "struct") and looks_like_function(remainder):
                close = find_matching_brace(masked, i)

                skip_reason = None
                if re.match(r"^friend\b", remainder):
                    skip_reason = "friend function"
                elif is_tmpl:
                    skip_reason = "template member function"
                elif top["is_template"]:
                    skip_reason = "member of a template class/struct"
                elif re.search(r"\b(constexpr|consteval)\b", remainder):
                    skip_reason = "constexpr/consteval function"
                elif any(f["kind"] == "namespace" and f["name"] is None for f in scope_stack):
                    skip_reason = "inside an anonymous namespace"

                if skip_reason:
                    label = re.sub(r"\s+", " ", seg_stripped)[:70]
                    warnings.append(f"left in header ({skip_reason}): {label}")
                    i = close + 1
                    pending_start = i
                    continue

                lstripped_masked = seg_masked.lstrip()
                leading_ws_len = len(seg_masked) - len(lstripped_masked)
                real_start = pending_start + leading_ws_len

                # A stray ';' right after the body (e.g. "int x() { ... };")
                # is just a no-op empty statement -- absorb it so we don't
                # end up emitting a double ';;' when we terminate the header
                # declaration ourselves.
                body_end = close
                j = close + 1
                while j < n and masked[j] in " \t":
                    j += 1
                if j < n and masked[j] == ";":
                    body_end = j

                class_chain = [f["name"] for f in scope_stack if f["kind"] in ("class", "struct")]
                ns_chain = [f["name"] for f in scope_stack if f["kind"] == "namespace" and f["name"]]

                candidates.append(Candidate(
                    real_start=real_start,
                    body_start=i,
                    body_end=body_end,
                    signature_original=original[real_start:i].rstrip(),
                    signature_masked=masked[real_start:i],
                    body_original=original[i:close + 1],
                    class_chain=class_chain,
                    ns_chain=ns_chain,
                ))
                i = body_end + 1
                pending_start = i
                continue

            # Anything else that opens a brace here (enum body, brace-init
            # member, nested/unknown construct, or a free function's body):
            # push an opaque scope and keep going -- we never look inside it.
            scope_stack.append({"kind": "other", "name": None, "is_template": False})
            pending_start = i + 1
            i += 1
            continue

        elif c == "}":
            if scope_stack:
                scope_stack.pop()
            pending_start = i + 1
            i += 1
            continue

        elif c == ":":
            if i + 1 < n and masked[i + 1] == ":":
                i += 2
                continue
            seg = masked[pending_start:i].strip()
            if re.match(r"^(public|private|protected)(\s+(slots|Q_SLOTS|signals|Q_SIGNALS))?$", seg):
                pending_start = i + 1
            i += 1
            continue

        elif c == ";":
            pending_start = i + 1
            i += 1
            continue

        elif c == "\n":
            # Preprocessor directives are line-based statements with no
            # trailing ';' -- flush them at the newline so they never glue
            # onto whatever declaration follows (e.g. #include right before
            # a class with no semicolon in between).
            if masked[pending_start:i].lstrip().startswith("#"):
                pending_start = i + 1
            i += 1
            continue

        else:
            i += 1

    return candidates, warnings


# ---------------------------------------------------------------------------
# Turning a candidate's signature into a qualified out-of-line definition.
# ---------------------------------------------------------------------------

def find_top_level_paren_pairs(text: str):
    """Balanced '(' / ')' pairs, ignoring any that live inside unclosed '<...>'
    (so a template argument like std::function<void(int)> doesn't get mistaken
    for a parameter list)."""
    pairs = []
    paren_depth = 0
    angle_depth = 0
    start = None
    for idx, ch in enumerate(text):
        if ch == "<":
            angle_depth += 1
        elif ch == ">":
            if angle_depth > 0:
                angle_depth -= 1
        elif ch == "(" and angle_depth == 0:
            if paren_depth == 0:
                start = idx
            paren_depth += 1
        elif ch == ")" and angle_depth == 0:
            paren_depth -= 1
            if paren_depth == 0 and start is not None:
                pairs.append((start, idx))
                start = None
    return pairs


def find_param_list(sig_masked: str):
    """Which top-level paren pair is the actual parameter list. Normally
    it's the first one -- except for operator() where the first pair is the
    empty '()' that's part of the operator token itself, and the real
    parameter list is the next pair."""
    pairs = find_top_level_paren_pairs(sig_masked)
    if not pairs:
        return None
    p0_start, _ = pairs[0]
    before = sig_masked[:p0_start].rstrip()
    if before.endswith("operator") and len(pairs) >= 2:
        return pairs[1]
    return pairs[0]


def split_suffix(suffix_masked: str, suffix_orig: str):
    """Split the text after a parameter list's ')' into (qualifiers, init_list).
    qualifiers is everything up to (not including) a top-level ':' that starts
    a constructor member-initializer-list; init_list is None if there isn't one."""
    depth = 0
    i = 0
    n = len(suffix_masked)
    while i < n:
        ch = suffix_masked[i]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth = max(0, depth - 1)
        elif ch == ":" and depth == 0:
            if i + 1 < n and suffix_masked[i + 1] == ":":
                i += 2
                continue
            return suffix_orig[:i], suffix_orig[i:].strip()
        i += 1
    return suffix_orig, None


def extract_name(prefix_masked: str, prefix_orig: str):
    trimmed_masked = prefix_masked.strip()
    lead_ws = len(prefix_masked) - len(prefix_masked.lstrip())

    op_match = None
    for m in re.finditer(r"\boperator\b", trimmed_masked):
        op_match = m  # keep the last match, if there is somehow more than one

    if op_match:
        name_start = lead_ws + op_match.start()
        before_orig = prefix_orig[:name_start]
        name_orig = prefix_orig[name_start:].strip()
        return name_orig, before_orig

    m = re.search(r"([~]?\w+)\s*$", trimmed_masked)
    if not m:
        return None, prefix_orig
    name_start = lead_ws + m.start(1)
    before_orig = prefix_orig[:name_start]
    name_orig = prefix_orig[name_start:].strip()
    return name_orig, before_orig


def strip_specifiers(before: str) -> str:
    return re.sub(r"\b(virtual|static|explicit|inline|friend)\b", "", before)


def strip_override_final(suffix: str) -> str:
    s = re.sub(r"\boverride\b", "", suffix)
    s = re.sub(r"\bfinal\b", "", s)
    s = s.strip()
    return f" {s}" if s else ""


def split_top_level(text_masked: str, text_orig: str):
    parts = []
    depth = 0
    last = 0
    for idx, ch in enumerate(text_masked):
        if ch in "([{<":
            depth += 1
        elif ch in ")]}>":
            depth = max(0, depth - 1)
        elif ch == "," and depth == 0:
            parts.append((last, idx))
            last = idx + 1
    parts.append((last, len(text_masked)))
    return [(text_orig[s:e], text_masked[s:e]) for s, e in parts]


def strip_param_defaults(params_orig: str, params_masked: str) -> str:
    if params_masked.strip() == "":
        return params_orig.strip()

    raw_parts = split_top_level(params_masked, params_orig)
    cleaned = []
    for orig_part, masked_part in raw_parts:
        depth = 0
        split_at = None
        for idx, ch in enumerate(masked_part):
            if ch in "([<":
                depth += 1
            elif ch in ")]>":
                depth = max(0, depth - 1)
            elif depth == 0 and ch == "=":
                prev_ch = masked_part[idx - 1] if idx > 0 else ""
                next_ch = masked_part[idx + 1] if idx + 1 < len(masked_part) else ""
                if prev_ch in "=!<>+-*/%&|^" or next_ch == "=":
                    continue
                split_at = idx
                break
            elif depth == 0 and ch == "{":
                split_at = idx
                break
        if split_at is not None:
            cleaned.append(orig_part[:split_at].rstrip())
        else:
            cleaned.append(orig_part.strip())
    return ", ".join(p for p in cleaned if p != "")


def format_body(body_original: str) -> str:
    if "\n" not in body_original:
        return body_original.strip()

    lines = body_original.split("\n")
    first = lines[0].strip()
    last = lines[-1].strip()
    inner = lines[1:-1]

    if inner:
        dedented = textwrap.dedent("\n".join(inner))
        reindented_lines = [("    " + l if l.strip() else "") for l in dedented.split("\n")]
        reindented = "\n".join(reindented_lines)
    else:
        reindented = ""

    parts = [first if first else "{"]
    if reindented:
        parts.append(reindented)
    parts.append(last if last else "}")
    return "\n".join(parts)


def build_cpp_definition(cand: Candidate):
    sig_masked = cand.signature_masked
    sig_original = cand.signature_original

    param_pair = find_param_list(sig_masked)
    if param_pair is None:
        return None, None, "no parameter list found"
    start, end = param_pair

    prefix_orig = sig_original[:start]
    prefix_masked = sig_masked[:start]
    params_orig = sig_original[start + 1:end]
    params_masked = sig_masked[start + 1:end]
    suffix_orig = sig_original[end + 1:]
    suffix_masked = sig_masked[end + 1:]

    name, before_orig = extract_name(prefix_masked, prefix_orig)
    if not name:
        return None, None, "could not determine the function name"

    qualifier = "::".join(cand.class_chain)
    qualified_name = f"{qualifier}::{name}"

    before_clean = strip_specifiers(before_orig).strip()
    lead = f"{before_clean} " if before_clean else ""

    params_clean = strip_param_defaults(params_orig, params_masked)

    qualifiers_orig, init_list_orig = split_suffix(suffix_masked, suffix_orig)
    suffix_clean = strip_override_final(qualifiers_orig)

    signature_line = f"{lead}{qualified_name}({params_clean}){suffix_clean}"
    if init_list_orig:
        signature_line += f" {init_list_orig}"
    signature_line = re.sub(r"[ \t]+", " ", signature_line).rstrip()

    body = format_body(cand.body_original)

    if "\n" in body:
        definition = f"{signature_line}\n{body}"
    else:
        definition = f"{signature_line} {body}"

    if init_list_orig:
        # A member-initializer-list is only legal on a definition -- strip it
        # from what stays behind in the header as a bare declaration.
        colon_rel = len(qualifiers_orig)
        abs_pos = len(prefix_orig) + 1 + len(params_orig) + 1 + colon_rel
        header_decl = sig_original[:abs_pos].rstrip()
    else:
        header_decl = sig_original

    return definition, header_decl, None


# ---------------------------------------------------------------------------
# Top-level processing
# ---------------------------------------------------------------------------

def process_header(header_path: Path):
    original = header_path.read_text()
    masked = mask_source(original)
    candidates, warnings = scan(original, masked)

    groups: "dict[tuple, list[str]]" = {}
    moved = 0
    for cand in candidates:
        definition, header_decl, err = build_cpp_definition(cand)
        if err:
            label = re.sub(r"\s+", " ", cand.signature_original)[:70]
            warnings.append(f"left in header (couldn't move: {err}): {label}")
            cand.skip_output = True
            continue
        cand.header_decl = header_decl
        groups.setdefault(tuple(cand.ns_chain), []).append(definition)
        moved += 1

    if moved == 0:
        return None, None, warnings, 0

    new_header = original
    for cand in sorted(candidates, key=lambda c: c.real_start, reverse=True):
        if cand.skip_output:
            continue
        replacement = cand.header_decl.rstrip() + ";"
        new_header = new_header[:cand.real_start] + replacement + new_header[cand.body_end + 1:]

    cpp_chunks = []
    for ns_chain, defs in groups.items():
        block = "\n\n".join(defs)
        if ns_chain:
            opener = "namespace " + "::".join(ns_chain) + " {\n\n"
            closer = "\n\n}  // namespace " + "::".join(ns_chain)
            block = opener + block + closer
        cpp_chunks.append(block)
    cpp_addition = "\n\n".join(cpp_chunks)

    return new_header, cpp_addition, warnings, moved


def main():
    parser = argparse.ArgumentParser(
        description="Move inline C++ member function bodies from a header into its companion .cpp file.",
    )
    parser.add_argument("header", type=Path, help="path to the header (.h) file")
    parser.add_argument("--dry-run", action="store_true",
                         help="print what would change without writing any files")
    args = parser.parse_args()

    header_path = args.header
    if not header_path.is_file():
        print(f"error: no such file: {header_path}", file=sys.stderr)
        sys.exit(1)

    cpp_path = header_path.with_suffix(".cpp")

    new_header, cpp_addition, warnings, moved = process_header(header_path)

    for w in warnings:
        print(f"warning: {w}", file=sys.stderr)

    if moved == 0:
        reason = "see warnings above" if warnings else "no inline method implementations found"
        print(f"{header_path}: nothing to move ({reason}).")
        return

    print(f"{header_path.name}: moving {moved} method implementation(s) to {cpp_path.name}")

    if args.dry_run:
        print("\n--- dry run: header would become ---\n")
        print(new_header)
        print("\n--- dry run: appended to companion .cpp ---\n")
        print(cpp_addition)
        return

    header_path.write_text(new_header)

    if cpp_path.exists():
        existing = cpp_path.read_text()
        if header_path.name not in existing:
            print(
                f"warning: {cpp_path.name} does not appear to #include \"{header_path.name}\" -- add it manually",
                file=sys.stderr,
            )
        new_cpp = existing.rstrip("\n") + "\n\n" + cpp_addition + "\n"
    else:
        new_cpp = f'#include "{header_path.name}"\n\n' + cpp_addition + "\n"
        print(f"note: created new file {cpp_path}", file=sys.stderr)

    cpp_path.write_text(new_cpp)


if __name__ == "__main__":
    main()
