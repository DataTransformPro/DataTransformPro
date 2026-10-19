#!/usr/bin/env python3
"""
Create the zip file uploaded for code review, per the rules in
ai/code_review_zip.md.

Usage:
    python3 script/cleanup/create_code_review_zip.py [--dry-run]

Includes src/, test/, include/, performance/ and ai/ (relative to the repo root),
excluding build-* directories, log/, temp/, tool/, data/, design/, image/, cmake/,
.claude/, and binary files. Also includes top-level
CLAUDE.md, README.md, CMakeLists.txt, and script/*/run_*.sh/build_*.sh scripts.

Writes dtp_code_review_YYYY_MM_DD_HH_MM_SS.zip to the repo base directory
(two levels above this script).
"""

from __future__ import annotations

import argparse
import zipfile
from datetime import datetime
from pathlib import Path

INCLUDE_DIRS = ["src", "test", "ai", "include", "performance"]

INCLUDE_ROOT_FILES = ["CLAUDE.md", "README.md", "CMakeLists.txt"]
INCLUDE_ROOT_GLOBS = ["script/*/run_*.sh", "script/*/build_*.sh"]

EXCLUDE_DIR_NAMES = {
    "log",
    "temp",
    "tool",
    "data",
    "design",
    "image",
    "cmake",
    ".claude",
}

BINARY_EXTENSIONS = {
    ".o", ".so", ".dylib", ".a", ".exe", ".dll",
    ".png", ".jpg", ".jpeg", ".gif", ".ico", ".bmp",
    ".pdf", ".zip",
}


def is_excluded_dir(name: str) -> bool:
    return name in EXCLUDE_DIR_NAMES or name.startswith("build-")


def collect_files(repo_root: Path) -> list[Path]:
    files: list[Path] = []
    for include_dir in INCLUDE_DIRS:
        base = repo_root / include_dir
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if path.is_dir():
                continue
            if any(is_excluded_dir(part) for part in path.relative_to(repo_root).parts[:-1]):
                continue
            if path.suffix.lower() in BINARY_EXTENSIONS:
                continue
            files.append(path)

    for name in INCLUDE_ROOT_FILES:
        path = repo_root / name
        if path.is_file():
            files.append(path)
    for pattern in INCLUDE_ROOT_GLOBS:
        for path in repo_root.glob(pattern):
            if path.is_file():
                files.append(path)

    return sorted(files)


def main():
    parser = argparse.ArgumentParser(
        description="Create the zip file uploaded for code review (see ai/code_review_zip.md).",
    )
    parser.add_argument("--dry-run", action="store_true",
                         help="list the files that would be zipped without writing the zip")
    args = parser.parse_args()

    repo_root = Path(__file__).resolve().parent.parent.parent
    files = collect_files(repo_root)

    if not files:
        print("error: no files found under " + ", ".join(f"{d}/" for d in INCLUDE_DIRS),
              file=__import__("sys").stderr)
        raise SystemExit(1)

    if args.dry_run:
        for f in files:
            print(f.relative_to(repo_root))
        print(f"\n{len(files)} file(s) would be zipped")
        return

    timestamp = datetime.now().strftime("%Y_%m_%d_%H_%M_%S")
    zip_path = repo_root / f"dtp_code_review_{timestamp}.zip"

    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as zf:
        for f in files:
            zf.write(f, f.relative_to(repo_root))

    print(f"created {zip_path.name} ({len(files)} files)")


if __name__ == "__main__":
    main()
