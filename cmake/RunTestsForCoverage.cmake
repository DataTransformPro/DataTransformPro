# Runs the test binary for coverage data collection.
# Exit code is intentionally ignored so lcov runs even when tests fail.
execute_process(COMMAND ${TEST_EXE})
