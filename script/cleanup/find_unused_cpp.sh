#!/usr/bin/env bash
# Finds C++ header and source files not referenced anywhere in the repo.
# Only scans src/ and test/ directories.
#
# Headers:  not #include-d by any file in src/ or test/.
# Sources:  not listed in any CMakeLists.txt / *.cmake build file.
#
# Usage:  script/cleanup/find_unused_cpp.sh

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC_DIR="$ROOT/src"
TEST_DIR="$ROOT/test"

# ── helpers ──────────────────────────────────────────────────────────────────

yellow() { printf '\033[33m%s\033[0m\n' "$*"; }
bold()   { printf '\033[1m%s\033[0m\n' "$*"; }

# ── collect all C++ files (src/ and test/ only) ──────────────────────────────

HEADERS=$(find "$SRC_DIR" "$TEST_DIR" \
  \( -name "*.h" -o -name "*.hpp" -o -name "*.hxx" \) -print \
  | sort)

SOURCES=$(find "$SRC_DIR" "$TEST_DIR" \
  \( -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" -o -name "*.c" \) -print \
  | sort)

CMAKE_FILES=$(find "$ROOT/src" "$ROOT/test" -maxdepth 1 \
  \( -name "CMakeLists.txt" -o -name "*.cmake" \) -print \
  | sort; find "$ROOT" -maxdepth 1 \
  \( -name "CMakeLists.txt" -o -name "*.cmake" \) -print | sort)

# ── 1. unused headers (not #include-d anywhere) ──────────────────────────────

bold ""
bold "════════════════════════════════════════"
bold " UNUSED HEADERS (not #included anywhere)"
bold "════════════════════════════════════════"

UNUSED_HEADER_COUNT=0

while IFS= read -r hdr; do
  [ -z "$hdr" ] && continue
  basename=$(basename "$hdr")

  if ! grep -rq \
       --include="*.h" --include="*.hpp" --include="*.hxx" \
       --include="*.cpp" --include="*.cc" --include="*.cxx" --include="*.c" \
       "#include.*[\"/<]${basename}[>\"]" "$SRC_DIR" "$TEST_DIR" 2>/dev/null; then
    relpath="${hdr#$ROOT/}"
    yellow "  $relpath"
    UNUSED_HEADER_COUNT=$((UNUSED_HEADER_COUNT + 1))
  fi
done <<< "$HEADERS"

[ "$UNUSED_HEADER_COUNT" -eq 0 ] && echo "  (none)"

# ── 2. unused sources (not referenced in any CMake file) ─────────────────────

bold ""
bold "════════════════════════════════════════════════════════════"
bold " UNUSED SOURCES (not referenced in CMakeLists.txt / *.cmake)"
bold "════════════════════════════════════════════════════════════"

UNUSED_SOURCE_COUNT=0

while IFS= read -r src; do
  [ -z "$src" ] && continue
  basename=$(basename "$src")

  cmake_hit=false
  while IFS= read -r cmake_file; do
    [ -z "$cmake_file" ] && continue
    if grep -q "$basename" "$cmake_file" 2>/dev/null; then
      cmake_hit=true
      break
    fi
  done <<< "$CMAKE_FILES"

  if ! $cmake_hit; then
    relpath="${src#$ROOT/}"
    yellow "  $relpath"
    UNUSED_SOURCE_COUNT=$((UNUSED_SOURCE_COUNT + 1))
  fi
done <<< "$SOURCES"

[ "$UNUSED_SOURCE_COUNT" -eq 0 ] && echo "  (none)"

# ── summary ──────────────────────────────────────────────────────────────────

bold ""
bold "════════════════"
bold " SUMMARY"
bold "════════════════"
echo "  Unused headers : $UNUSED_HEADER_COUNT"
echo "  Unused sources : $UNUSED_SOURCE_COUNT"
echo ""
echo "  Review carefully before deleting — some files may be"
echo "  included via generated paths or wildcard globs in CMake."
echo ""
