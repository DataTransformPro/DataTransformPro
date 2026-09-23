# Self-contained coverage runner invoked by the 'coverage' cmake target.
#
# Required -D arguments: TEST_EXE, BUILD_DIR, SRC_DIR, CTEST_EXE
# Optional -D argument:  EXCLUDE_FILES — comma-separated list of source files (relative to
#                         SRC_DIR) to exclude from the report, e.g. "app/DataTransformPro.cpp"
#
# Uses ctest (one process per test case) so a crashing test doesn't destroy
# profile data from the tests that ran before it.

# Remove stale profraw files from previous runs
file(GLOB OLD_PROFRAW "${BUILD_DIR}/coverage_*.profraw")
foreach(f ${OLD_PROFRAW})
    file(REMOVE "${f}")
endforeach()

# set(ENV{...}) propagates into child processes launched by execute_process
set(ENV{LLVM_PROFILE_FILE} "${BUILD_DIR}/coverage_%p.profraw")

execute_process(
    COMMAND ${CTEST_EXE} --test-dir ${BUILD_DIR} --output-on-failure
)

file(GLOB PROFRAW_FILES "${BUILD_DIR}/coverage_*.profraw")
if(NOT PROFRAW_FILES)
    message(FATAL_ERROR "No .profraw files found — did the tests run?")
endif()

execute_process(
    COMMAND xcrun llvm-profdata merge -sparse ${PROFRAW_FILES}
            -o ${BUILD_DIR}/coverage.profdata
    RESULT_VARIABLE MERGE_RESULT
)
if(MERGE_RESULT)
    message(FATAL_ERROR "llvm-profdata merge failed (${MERGE_RESULT})")
endif()

# Explicitly excluded source files (e.g. thin entry points not worth measuring), on top of the
# third-party/test directories ignored below.
set(EXCLUDE_IGNORE_ARGS "")
string(REPLACE "," ";" EXCLUDE_FILES_LIST "${EXCLUDE_FILES}")
foreach(f ${EXCLUDE_FILES_LIST})
    list(APPEND EXCLUDE_IGNORE_ARGS "-ignore-filename-regex=.*/${f}$")
endforeach()

execute_process(
    COMMAND xcrun llvm-cov show ${TEST_EXE}
            -instr-profile=${BUILD_DIR}/coverage.profdata
            -format=html
            -output-dir=${BUILD_DIR}/coverage_html
            -ignore-filename-regex=.*/Catch2/.*
            -ignore-filename-regex=.*/catch2/.*
            -ignore-filename-regex=.*/nlohmann/.*
            -ignore-filename-regex=.*/boost/.*
            -ignore-filename-regex=.*/spdlog/.*
            -ignore-filename-regex=.*/cpptrace/.*
            -ignore-filename-regex=.*/experiment/.*
            -ignore-filename-regex=.*/test/.*
            ${EXCLUDE_IGNORE_ARGS}
            ${SRC_DIR}/src
)

message(STATUS "Coverage report: ${BUILD_DIR}/coverage_html/index.html")
