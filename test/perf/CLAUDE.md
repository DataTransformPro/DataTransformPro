# Performance tests

`perf_report` — only with `-DENABLE_PERF_TESTS=ON`, in `build-profile` (never ASan/Debug). Runs
`PerfDataGenerator` (deterministic CSVs in `DTP_PERF_DATA_DIR`, up to 10 GB; `-DDTP_PERF_LARGE=OFF` stops at 1 GB; files >= 1 GB are deleted after the run unless `-DDTP_PERF_CLEANUP=OFF`),
`LoadBenchmark` once per file, then `PerfReport` → `performance/<os>_load_perf_report.html` (`osx_`/`windows_`/`linux_` prefix).
Sources in `test/perf/`, driver `cmake/RunPerf.cmake`. CTest: `ctest -C Perf -L perf`.
