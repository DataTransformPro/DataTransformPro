#!/bin/sh

cd "$(dirname "$0")/../.." || exit 1

if [ "$(uname -s)" != "Linux" ]; then
    echo "Error: valgrind is only supported on Linux (detected $(uname -s))." >&2
    exit 1
fi

# Run the special, valgrind-friendly build - the standard 'debug' target is ASan-instrumented
# (see CMakeLists.txt), and ASan + Valgrind can't coexist: the ASan runtime must be first in
# the process's library list, which valgrind's own instrumentation prevents, so an ASan binary
# aborts before main() runs under valgrind. Configure this build with:
#   cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF -B build-debug-noasan
TARGET=./build-debug-noasan/DataTransformPro

if [ ! -x "$TARGET" ]; then
    echo "Error: $TARGET not found or not executable." >&2
    echo "Build it with: cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF -B build-debug-noasan && cmake --build build-debug-noasan --target DataTransformPro" >&2
    exit 1
fi

valgrind --tool=memcheck \
         --leak-check=full \
         --show-leak-kinds=all \
         --track-origins=yes \
         --smc-check=all \
         --error-exitcode=99 \
         --log-file=valgrind_report.txt \
         "$TARGET"
status=$?

if [ "$status" -eq 99 ]; then
    echo "Valgrind detected errors - see valgrind_report.txt" >&2
elif [ "$status" -ne 0 ]; then
    echo "Valgrind itself failed to run (exit $status) - see valgrind_report.txt" >&2
fi

exit "$status"
