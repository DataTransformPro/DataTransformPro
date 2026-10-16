#!/bin/bash
# Verify every C++ header under src/ uses an include guard prefixed with DTP_.
# Exits non-zero (failing the build) and lists the offending files if any are found.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(cd "$SCRIPT_DIR/../.." && pwd)"
SRC_DIR="$REPO_DIR/src"
OUTPUT_FILE="$REPO_DIR/BAD_INCLUDE_GUARDS.txt"

bad_files=()

while IFS= read -r -d '' file; do
    guard=$(grep -m1 -E '^#ifndef[[:space:]]+[A-Za-z_][A-Za-z0-9_]*' "$file" | awk '{print $2}' || true)
    if [[ -z "$guard" || "$guard" != DTP_* ]]; then
        bad_files+=("$file ${guard:-none}")
    fi
done < <(find "$SRC_DIR" -name '*.h' -print0)

if [[ ${#bad_files[@]} -gt 0 ]]; then
    printf '%s\n' "${bad_files[@]}" > "$OUTPUT_FILE"
    echo "Header files with include guards not prefixed with 'DTP_' written to $OUTPUT_FILE" >&2
    exit 1
fi

rm -f "$OUTPUT_FILE"
exit 0
