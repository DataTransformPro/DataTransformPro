#!/bin/zsh
# Builds and runs code coverage for UnitTests.
# Output: build-coverage/coverage_html/index.html
#
# Uses RelWithDebInfo — do NOT use Debug here, it inherits -fsanitize=address
# which is incompatible with --coverage.

set -e

SCRIPT_DIR="${0:a:h}"
ROOT="${SCRIPT_DIR}/.."
BUILD_DIR="${ROOT}/build-coverage"

# Source files (relative to repo root) to exclude from the coverage report
# Add/remove paths here as needed.
# Joined with commas (not semicolons) since CMake treats ';' as a list separator and would
# otherwise split this value apart when passing it through to the 'coverage' build target.
COVERAGE_EXCLUDES=(
    "src/app/DataTransformPro.cpp"
    "src/app/DataTransformPro.h"
    "src/worker/ReportGenerator.cpp"
    "src/worker/ReportGenerator.h"
    "src/system/CrashHelper.cpp"
    "src/model/SingleReport.cpp"
    "src/model/SingleReport.h"
)

COVERAGE_EXCLUDE_FILES="${(j:,:)COVERAGE_EXCLUDES}"

mkdir -p "${BUILD_DIR}/temp"
cd "${BUILD_DIR}"

cmake "${ROOT}" \
    -DENABLE_COVERAGE=ON \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCOVERAGE_EXCLUDE_FILES="${COVERAGE_EXCLUDE_FILES}" \
    -DQt6Charts_DIR=/opt/homebrew/Cellar/qtcharts/6.11.1/lib/cmake/Qt6Charts

cmake --build . --target coverage -- -j4

echo ""
echo "Open: ${BUILD_DIR}/coverage_html/index.html"
open "${BUILD_DIR}/coverage_html/index.html"
