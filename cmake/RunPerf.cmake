# Load-performance runner invoked by the 'perf_report' cmake target.
#
# Required -D arguments: BENCH_EXE, REPORT_EXE, DATA_DIR, REPO_DIR, OUT_DIR, REPORT_DIR,
#                        REPORT_NAME (e.g. osx_load_perf_report.html - OS-prefixed by CMakeLists.txt)
# Optional -D arguments: PURGE=ON  run 'sudo -n purge' (macOS) before each file so its first
#                                  iteration is a cold-cache load; needs passwordless sudo for purge
#                        EVICT=ON  pass --evict-cache to LoadBenchmark (Linux posix_fadvise)
#                        CLEANUP=ON  delete generated files >= 1 GB once the report is written
#
# Runs LoadBenchmark once per file (fresh process = fresh heap), collects one JSON per file in
# ${OUT_DIR}/results, then PerfReport turns them into ${REPORT_DIR}/${REPORT_NAME}.

foreach(var BENCH_EXE REPORT_EXE DATA_DIR REPO_DIR OUT_DIR REPORT_DIR REPORT_NAME)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "RunPerf.cmake: -D${var}=... is required")
    endif()
endforeach()

string(TIMESTAMP START_SEC "%s" UTC)

set(RESULTS_DIR "${OUT_DIR}/results")
file(REMOVE_RECURSE "${RESULTS_DIR}")
file(MAKE_DIRECTORY "${RESULTS_DIR}")

# real-world fixtures from the repo, then whatever PerfDataGenerator produced for this configuration
set(FILES
    "${REPO_DIR}/data/medium_154.csv"
    "${REPO_DIR}/data/gene_cancer_sig_neg.csv"
    "${REPO_DIR}/data/mmc2.csv"
)
if(EXISTS "${DATA_DIR}/manifest.txt")
    file(STRINGS "${DATA_DIR}/manifest.txt" GENERATED)
    list(APPEND FILES ${GENERATED})
else()
    message(WARNING "RunPerf.cmake: ${DATA_DIR}/manifest.txt not found - only the data/ fixtures will be benchmarked")
endif()

set(CACHE_NOTE "warm - page cache not purged; 'First run' may be cold or warm")
if(PURGE)
    set(CACHE_NOTE "purged (sudo purge) before each file; 'First run' is a cold-cache load")
elseif(EVICT)
    set(CACHE_NOTE "file evicted (posix_fadvise) before each file; 'First run' is a cold-cache load")
endif()

foreach(file IN LISTS FILES)
    if(NOT EXISTS "${file}")
        message(WARNING "RunPerf.cmake: missing ${file} - skipped")
        continue()
    endif()
    get_filename_component(name "${file}" NAME_WE)
    file(SIZE "${file}" bytes)

    # many runs where setup dominates, few where a single load takes seconds
    if(bytes LESS 1000000)
        set(iterations 30)
    elseif(bytes LESS 100000000)
        set(iterations 10)
    elseif(bytes LESS 1000000000)
        set(iterations 5)
    else()
        set(iterations 3)
    endif()

    if(PURGE)
        execute_process(COMMAND sudo -n purge RESULT_VARIABLE purge_rc OUTPUT_QUIET ERROR_QUIET)
        if(NOT purge_rc EQUAL 0)
            message(WARNING "RunPerf.cmake: 'sudo -n purge' failed - 'First run' for ${name} is not guaranteed cold")
        endif()
    endif()

    set(extra "")
    if(EVICT)
        set(extra "--evict-cache")
    endif()

    message(STATUS "Benchmarking ${name} (${bytes} bytes, ${iterations} iterations)")
    execute_process(
        COMMAND "${BENCH_EXE}" "${file}" --json "${RESULTS_DIR}/${name}.json" --iterations ${iterations} --name ${name} ${extra}
        WORKING_DIRECTORY "${OUT_DIR}"
        RESULT_VARIABLE rc
        OUTPUT_QUIET
        TIMEOUT 7200
    )
    if(NOT rc EQUAL 0)
        # a failed load is recorded in the json and shown in the report; keep going
        message(WARNING "RunPerf.cmake: LoadBenchmark returned '${rc}' for ${name}")
    endif()
endforeach()

execute_process(COMMAND git -C "${REPO_DIR}" rev-parse --short HEAD OUTPUT_VARIABLE SHA OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND git -C "${REPO_DIR}" log -1 "--format=%cd" "--date=format:%Y-%m-%d %H:%M %z"
                OUTPUT_VARIABLE COMMIT_DATE OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND git -C "${REPO_DIR}" status --porcelain --untracked-files=no OUTPUT_VARIABLE DIRTY ERROR_QUIET)
if(NOT SHA)
    set(SHA "unknown")
elseif(DIRTY)
    set(SHA "${SHA}-dirty")
endif()

string(TIMESTAMP END_SEC "%s" UTC)
math(EXPR TOTAL_SEC "${END_SEC} - ${START_SEC}")

execute_process(
    COMMAND "${REPORT_EXE}" --results "${RESULTS_DIR}" --out "${REPORT_DIR}/${REPORT_NAME}"
            --sha "${SHA}" --commit-date "${COMMIT_DATE}" --total-sec ${TOTAL_SEC} --cache "${CACHE_NOTE}"
    RESULT_VARIABLE report_rc
)
if(NOT report_rc EQUAL 0)
    message(FATAL_ERROR "PerfReport failed (${report_rc})")
endif()
message(STATUS "Load performance report: ${REPORT_DIR}/${REPORT_NAME}")

# delete generated files >= 1 GB (and their sidecars, so the generator rewrites them next run);
# the data/ fixtures are never touched
if(CLEANUP)
    foreach(file IN LISTS GENERATED)
        if(NOT EXISTS "${file}")
            continue()
        endif()
        file(SIZE "${file}" bytes)
        if(bytes GREATER_EQUAL 1000000000)
            file(REMOVE "${file}" "${file}.meta.json")
            message(STATUS "Removed ${file}")
        endif()
    endforeach()
endif()
