# DataTransformPro

A Qt6/C++20 desktop application for loading, viewing, and transforming large tabular/CSV
files. Built around a `DataFrame` model backed by a memory-mapped CSV reader (`MemoryMap`),
so multi-GB files open and scroll responsively without loading fully into RAM.

## Status

**Alpha.** Core loading, viewing, and statistics workflows are functional, but the
following are not yet complete:

- Categories (category column type support)
- Updating dataframes (in-place edits)
- Reporting plugins

## Philosophy

- Responsiveness on multi-GB CSVs; low memory usage.
- Predictable behaviour over clever optimizations.
- Clear C++20 over template metaprogramming.
- Small incremental changes over rewrites; stable APIs.
- Cross-platform design (macOS/Windows 10+/Linux)

## Architecture overview

- **`core/`** — filesystem paths, IDs, a UI-thread pub-sub messaging system, hashing,
  string utilities, date parsing.
- **`io/`** — IO constants (file/dir names, delimiters, log file location).
- **`math/`** — statistics and numeric algorithms (mean/min/max/median/sum, KDE,
  category/date/string stats, RNG).
- **`model/`** — the `DataFrame` data model and its memory-mapped CSV reader/parser
  (`MemoryMap`/`FastParser`), async loading, per-type column converters, the `Workspace`
  that owns loaded dataframes and persists as JSON, and the layered preference system.
- **`controller/`** — file open/load orchestration.
- **`worker/`** — background `QThread` workers for loading, statistics, and reporting.
- **`qt/`** — widgets, dialogs, Qt models, and UI helpers.
- **`plugin/`** — a `QPluginLoader`-based plugin system for extending statistics and
  widget functionality.
- **`app/`** — the main application window.

In future, loaded dataframes will be edited copy-on-write: edits are applied to a working copy and never
touch the original file until an explicit save.

## Build

Requires CMake and Qt6 (Core, Gui, Widgets, Test), plus `nlohmann_json` (found via
`find_package`). `cpptrace`, `plugin_api`, and `Catch2` are fetched automatically via CMake
FetchContent. C++20.

```sh
./refresh_cmake.sh
cmake --build build-debug --target DataTransformPro -- -j4
```

Key build targets:

- `DataTransformPro` — the application.
- `UnitTests` — the Catch2 unit test suite.
- `Regression` — Qt UI/application regression tests.
- `RunFieldAnalyzerDialog` / `RunPluginDialog` / `RunPreferenceDialog` / `ThreadRunner` —
  standalone dialog and concurrency test harnesses.
- `PreferenceFileGenerator` — fast-iteration target for preference JSON generation; skips
  `PROJECT_SOURCES`.
- `KDE` — standalone kernel density estimation test executable.

## Tests

```sh
cd build-debug
cmake --build . --target UnitTests -- -j4
./UnitTests                                  # everything
./UnitTests "[UserPreferenceList]"           # by Catch2 tag
```

## Profiling

1. Build a profiling binary (a `RelWithDebInfo` build in `build-profile/`, configured once
   and rebuilt after code changes):

   ```sh
   ./build_profiling.sh
   ```

2. Launch it:

   ```sh
   ./run_profiling.sh
   ```

3. In CLion, attach the profiler to the running `DataTransformPro` process
   (Run > Attach Profiler to Process...).
4. Perform the sequence of actions in the UI you want to profile.
5. Quit the application (or stop the profiler) to end the sampling session and generate
   the report.

## Valgrind (Linux only)

The standard debug build is ASan-instrumented (see `CMakeLists.txt`), and ASan and
Valgrind can't coexist in the same binary, so Valgrind runs against a separate,
non-ASan debug build (`build-debug-noasan/`).

1. Configure that build directory (once, or again if `CMakeLists.txt` changes):

   ```sh
   cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF -B build-debug-noasan
   ```

2. Build the app binary (rerun after code changes):

   ```sh
   ./build_valgrind.sh
   ```

3. Run it under Valgrind's memcheck tool:

   ```sh
   ./run_valgrind.sh
   ```

   This can only run on Linux, and writes a full leak-check report to
   `valgrind_report.txt` (exit code `99` if Valgrind found errors).

## Code coverage

```sh
script/run_coverage.sh
```

Configures and builds a separate `RelWithDebInfo` coverage build in `build-coverage/`
(coverage instrumentation is incompatible with the ASan-instrumented debug build), runs
`UnitTests` under it, and opens the generated HTML report at
`build-coverage/coverage_html/index.html`. The script hardcodes a Homebrew
`Qt6Charts_DIR` path — adjust it if your Qt install location differs.

See `CLAUDE.md` for full development, build, and testing details.