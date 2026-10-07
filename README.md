# DataTransformPro

A Qt6/C++20 desktop application for loading, viewing, and transforming large tabular/CSV
files. Multi-GB files open and scroll responsively with a minimum of memory usage.

## Philosophy

- Responsiveness on multi-GB CSVs; low memory usage.
- Clear and straightforward C++20 code style (I don't try to be clever). 
- Small incremental changes over rewrites; stable APIs.
- Cross-platform design (macOS/Windows/Linux)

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
- `SamplePlugins` — (macOS only) builds dummy plugins into `test/samplePlugins/` for testing
  the plugin library and dialogs; `RunPluginDialog --samples` displays them.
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


## Plugin Model

DataTransformPro uses a plugin-based architecture, where plugins are dynamically loaded
at runtime. This allows for extensibility and customization of the application's
functionality without modifying the core codebase. Each plugin is responsible for
providing specific functionality, such as data transformation, visualization, or
analysis. The core application provides a framework for loading and managing these
plugins, and the plugins can interact with the core application through well-defined
interfaces. 

Plugins can be developed and distributed independently, allowing for a
rich ecosystem of extensions and customizations.

Plugins are loaded from a `plugins/` directory next to the executable (CMake copies the
repo's `plugins/` folder there at build time).

### Sample plugins (testing)

`test/samplePlugins/` holds dummy plugins (macOS `.dylib`s, git-ignored) built from the
sources in `test/samplePlugins/src/` by the `SamplePlugins` target, so the plugin library and
plugin dialogs can be tested without the separate plugin repository. They cover each plugin
interface (report, widget, kernel density), a range of versions and license states, and one
plugin with an unknown interface that must be rejected.

```sh
cd build-debug
cmake --build . --target SamplePlugins -- -j4   # also built by UnitTests / RunPluginDialog
./UnitTests "[SamplePlugins]"
./RunPluginDialog --samples
```

The plugins are compiled with the flags of the build directory that built them, so dylibs
from the ASan `build-debug` only load into ASan builds — rebuild `SamplePlugins` from the
build directory you're testing.

## TODO
- Updating dataframes (in-place edits)
- transformers and data mapping
