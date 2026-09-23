#!/bin/zsh
# Builds DataTransformPro for perf profiling (dtrace, sample, Instruments, ...).
# Output: build-profile/DataTransformPro
#
# Uses RelWithDebInfo — optimized codegen close to a real build, but keeps -g debug
# symbols so profiler stacks resolve function/line info. Do NOT use Debug here: it
# inherits -fsanitize=address (see CMakeLists.txt), and ASan's malloc/free interception
# + stack unwinding on every allocation swamps a profile with sanitizer overhead
# instead of real app hot paths.

set -e

SCRIPT_DIR="${0:a:h}"
ROOT="${SCRIPT_DIR}/.."
BUILD_DIR="${ROOT}/build-profile"

mkdir -p "${BUILD_DIR}/temp"
[ -e "${BUILD_DIR}/data" ] || ln -s "${ROOT}/data" "${BUILD_DIR}/data"

cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -B "${BUILD_DIR}"
cmake --build "${BUILD_DIR}" --target DataTransformPro -- -j4

echo ""
echo "Run: ${BUILD_DIR}/DataTransformPro"
