#!/usr/bin/env python3
"""
Remove trailing comments from #endif lines in C++ header files.

e.g.

    #endif  // DTP_WORKSPACEMESSAGE_H

becomes

    #endif

Usage:
    python3 script/cleanup/clean_endif.py

Always walks the repo's src/ and test/ directories (relative to this
script's location) recursively for *.h/*.hpp files -- no arguments needed.
"""

from __future__ import annotations

import re
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent.parent
SCAN_DIRS = [REPO_ROOT / "src", REPO_ROOT / "test"]
HEADER_SUFFIXES = {".h", ".hpp"}

# '#endif' (optionally with leading whitespace), followed by an optional
# trailing '//' or '/* ... */' comment, which is what gets stripped.
ENDIF_RE = re.compile(
    r"^(?P<indent>[ \t]*#[ \t]*endif)"
    r"(?P<sep>[ \t]*)"
    r"(?P<comment>//.*|/\*.*\*/[ \t]*)$"
)


def clean_line(line: str) -> str | None:
    """Return the cleaned line, or None if this line needed no change."""
    stripped = line.rstrip("\n")
    m = ENDIF_RE.match(stripped)
    if not m:
        return None
    return m.group("indent")


def process_file(path: Path) -> int:
    """Strip trailing comments from #endif lines. Returns the number of
    lines changed."""
    original = path.read_text()
    lines = original.splitlines(keepends=True)

    changed = 0
    new_lines = []
    for line in lines:
        newline = "\n" if line.endswith("\n") else ""
        cleaned = clean_line(line)
        if cleaned is None:
            new_lines.append(line)
        else:
            new_lines.append(cleaned + newline)
            changed += 1

    if changed:
        path.write_text("".join(new_lines))
    return changed


def iter_headers():
    for d in SCAN_DIRS:
        for suffix in HEADER_SUFFIXES:
            yield from sorted(d.rglob(f"*{suffix}"))


def main():
    total_files = 0
    total_lines = 0
    for header_path in iter_headers():
        changed = process_file(header_path)
        if changed:
            total_files += 1
            total_lines += changed
            print(f"{header_path}: cleaned {changed} #endif line(s)")

    if total_files == 0:
        print("nothing to clean.")
    else:
        print(f"cleaned {total_lines} #endif line(s) across {total_files} file(s)")


if __name__ == "__main__":
    main()
