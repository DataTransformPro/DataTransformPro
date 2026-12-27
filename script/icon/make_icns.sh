#!/usr/bin/env bash
# Build the macOS application icon image/DataTransformPro.icns from image/DataTransformPro.svg.
# Run it after the logo changes, and commit the result. macOS only; needs rsvg-convert (brew install librsvg).
set -euo pipefail

if ! command -v rsvg-convert &> /dev/null; then
    echo "Error: rsvg-convert not found in PATH (brew install librsvg)." >&2
    exit 1
fi

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
WORK_DIR="$(mktemp -d)"
trap 'rm -rf "$WORK_DIR"' EXIT
ICONSET="$WORK_DIR/DataTransformPro.iconset"
mkdir "$ICONSET"

# The macOS icon shape: 824 px artwork centred in 1024 px, with a corner radius of 184 px. The logo
# fills its 220 px square with a 20 px radius, so add the margin and round the corners further.
sed -e 's/width="220" height="220" viewBox="0 0 220 220"/width="1024" height="1024" viewBox="-26.7 -26.7 273.4 273.4"/' \
    -e 's/rx="20"/rx="49"/' "$REPO_ROOT/image/DataTransformPro.svg" > "$WORK_DIR/icon.svg"
if ! grep -q 'viewBox="-26.7' "$WORK_DIR/icon.svg" || ! grep -q 'rx="49"' "$WORK_DIR/icon.svg"; then
    echo "Error: the logo's size or corner radius changed - update the values in this script." >&2
    exit 1
fi

for size in 16 32 128 256 512; do
    rsvg-convert -w $size -h $size "$WORK_DIR/icon.svg" -o "$ICONSET/icon_${size}x${size}.png"
    rsvg-convert -w $((size * 2)) -h $((size * 2)) "$WORK_DIR/icon.svg" -o "$ICONSET/icon_${size}x${size}@2x.png"
done
iconutil -c icns "$ICONSET" -o "$REPO_ROOT/image/DataTransformPro.icns"
echo "Wrote image/DataTransformPro.icns"
