#!/usr/bin/env python3
"""
Create the zip file uploaded for code review, per the rules in
ai/code_review_zip.md. Change both together.

Usage:
    python3 script/cleanup/create_code_review_zip.py [--dry-run]

Only files tracked by Git are zipped. A generated REVIEW_CONTEXT.md adds the
commit and the "Reviewer notes" section of ai/code_review_zip.md.

Writes dtp_code_review_YYYY_MM_DD_HH_MM_SS.zip to the repo base directory
(two levels above this script).
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import zipfile
from datetime import datetime
from fnmatch import fnmatchcase
from pathlib import Path

RULES_FILE = "ai/code_review_zip.md"
NOTES_HEADING = "## Reviewer notes"
CONTEXT_FILE = "REVIEW_CONTEXT.md"

# All paths are relative to the repo root. "*" also matches "/"
INCLUDE_PATTERNS = [
    "src/*", "test/*", "tool/*", "cmake/*", "script/*", "performance/*", "ai/*", "data/*",
    "design/*.md", "design/*.txt", "library_license/*", "image/image.qrc",
    "CMakeLists.txt", "CLAUDE.md", "README.md", "SETUP.md", "LICENSE",
    ".clang-format", ".gitattributes", ".gitignore",
]
EXCLUDE_PATTERNS = ["test/regression/*"]

DATA_PREFIX = "data/"
MAX_DATA_FILE_BYTES = 1024 * 1024
BINARY_PROBE_BYTES = 8192


def git(repo_root: Path, *args: str) -> str:
    return subprocess.run(["git", *args], cwd=repo_root, check=True, capture_output=True, encoding="utf-8").stdout


def git_files(repo_root: Path, *args: str) -> list[str]:
    return sorted(name for name in git(repo_root, "ls-files", "-z", *args).split("\0") if name)


def matches_rules(name: str) -> bool:
    if any(fnmatchcase(name, pattern) for pattern in EXCLUDE_PATTERNS):
        return False
    return any(fnmatchcase(name, pattern) for pattern in INCLUDE_PATTERNS)


def is_binary(path: Path) -> bool:
    with path.open("rb") as f:
        return b"\0" in f.read(BINARY_PROBE_BYTES)


def collect_files(repo_root: Path) -> tuple[list[str], list[str]]:
    """Return the files to zip, and the data files left out because of their size."""
    files: list[str] = []
    too_large: list[str] = []
    for name in git_files(repo_root):
        path = repo_root / name
        # a tracked file can be deleted on disk
        if not matches_rules(name) or not path.is_file():
            continue
        if name.startswith(DATA_PREFIX) and path.stat().st_size > MAX_DATA_FILE_BYTES:
            too_large.append(name)
        elif not is_binary(path):
            files.append(name)
    return files, too_large


def reviewer_notes(repo_root: Path) -> str:
    text = (repo_root / RULES_FILE).read_text(encoding="utf-8")
    _, heading, rest = text.partition(f"\n{NOTES_HEADING}\n")
    if not heading:
        raise SystemExit(f"error: no '{NOTES_HEADING}' section in {RULES_FILE}")
    return NOTES_HEADING + "\n" + rest.split("\n## ", 1)[0].rstrip() + "\n"


def review_context(repo_root: Path, created: datetime, too_large: list[str]) -> str:
    commit = git(repo_root, "log", "-1", "--format=%H %cs %s").strip()
    branch = git(repo_root, "branch", "--show-current").strip() or "(detached HEAD)"
    changed = git(repo_root, "status", "--short", "--untracked-files=no").splitlines()

    lines = [
        "# Review context", "",
        f"- Created: {created:%Y-%m-%d %H:%M:%S}",
        f"- Commit: {commit}",
        f"- Branch: {branch}",
        f"- Uncommitted changes: {len(changed)} file(s)",
    ]
    lines += [f"  - `{line}`" for line in changed]
    lines.append(f"- Data files left out because of their size: {', '.join(too_large) or 'none'}")
    return "\n".join(lines) + "\n\n" + reviewer_notes(repo_root)


def main():
    parser = argparse.ArgumentParser(
        description=f"Create the zip file uploaded for code review (see {RULES_FILE}).",
    )
    parser.add_argument("--dry-run", action="store_true",
                        help="list the files that would be zipped without writing the zip")
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parent.parent.parent
    files, too_large = collect_files(repo_root)
    if not files:
        raise SystemExit("error: no files match the rules")

    created = datetime.now()
    context = review_context(repo_root, created, too_large)

    for name in git_files(repo_root, "--others", "--exclude-standard"):
        if matches_rules(name):
            print(f"warning: untracked, not included: {name}", file=sys.stderr)

    if args.dry_run:
        print("\n".join([CONTEXT_FILE, *files]))
        print(f"\n{len(files) + 1} file(s) would be zipped")
        return

    zip_path = repo_root / f"dtp_code_review_{created:%Y_%m_%d_%H_%M_%S}.zip"
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        zf.writestr(CONTEXT_FILE, context)
        for name in files:
            zf.write(repo_root / name, name)

    print(f"created {zip_path.name} ({len(files) + 1} files)")


if __name__ == "__main__":
    main()
