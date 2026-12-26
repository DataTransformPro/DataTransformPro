# Setup

Tasks to build DataTransformPro from a clean checkout.

## 1. Prerequisites

- [ ] CMake >= 4.2
- [ ] C++20 compiler (macOS: Apple Clang from Xcode or its Command Line Tools)
- [ ] Qt6 6.11–6.12 (`Core`, `Gui`, `Widgets`, `Test`)
- [ ] nlohmann-json >= 3.11.3
- [ ] Boost (headers only, for Boost.CRC)
- [ ] Internet access for first `cmake ..` (fetches `cpptrace`, `plugin_api` and `Catch2`)
- [ ] GitHub SSH key with access to `DataTransformPro/plugin-api` (`plugin_api` is fetched over SSH)

`spdlog` is vendored in `include/spdlog` — no install needed.

## 2. Install dependencies

**macOS**
```sh
xcode-select --install                 # skip if Xcode or the Command Line Tools are installed
brew install cmake qt nlohmann-json boost
```

`CMakeLists.txt` rejects Qt 6.13 and later. Check the installed version with `brew list --versions qt`.

**Linux** (untested build target — only `DTP_OSX` is defined)
```sh
sudo apt install qt6-base-dev libqt6charts6-dev nlohmann-json3-dev libboost-dev
sudo apt-get install libboost-all-dev
sudo apt install catch2
```

**Windows**
- Not yet supported.

## 3. Build

```sh
mkdir -p plugins                       # git-ignored, but the build copies it and fails if it is missing
script/cleanup/refresh_cmake.sh        # wipes ./build and re-runs cmake
cmake --build build --target DataTransformPro -- -j4
```

Prefer `build-debug` for day-to-day work (Debug builds have `-fsanitize=address`):
```sh
cmake -DCMAKE_BUILD_TYPE=Debug -B build-debug      # first time only
cmake --build build-debug --target <target> -- -j4
```

Key targets: `DataTransformPro`, `UnitTests`, `Regression`, `RunFieldAnalyzerDialog`,
`RunPreferenceDialog`, `RunPluginDialog`, `RunChoosePluginDialog`, `RunRenameDialog`, `ThreadRunner`,
`PreferenceFileGenerator`, `KDE`, `SamplePlugins` (macOS only).

## 4. Before running

```sh
mkdir -p temp build-debug/temp         # from the repo root
```

- Both `temp/` directories are git-ignored and not created by CMake. Only the tests need them.
- Tests that save/load files in `build-debug/temp` (e.g. `UserPreferenceListTest`) silently no-op
  without it, showing up as size-mismatch failures rather than a clear error.
- Other tests (e.g. `WorkspaceTest`) write to `temp/` in the repo root, and fail with filesystem or
  JSON parse errors without it.
- Logs go to `log/` under the directory you launch from. `log/` is created automatically.

## 5. Run tests

```sh
cd build-debug
cmake --build . --target UnitTests -- -j4
./UnitTests                                   # run everything
./UnitTests "[UserPreferenceList]"            # filter by tag
./UnitTests "UserPreferenceList - domain"     # single test case (plain arg, not -c)
```

## Optional: coverage

Use `RelWithDebInfo`, not Debug (conflicts with `-fsanitize=address`):
```sh
script/test_coverage/run_coverage.sh
# or: cmake -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo .. && cmake --build . --target coverage
```

## Optional: profiling

Don't profile against `build-debug` — it has `-fsanitize=address` on by default (see
`CMakeLists.txt`), and ASan's malloc/free interception plus per-allocation stack unwinding
swamps a trace with sanitizer overhead instead of real app hot paths.

```sh
script/profiling/build_profiling.sh
# or: cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -B build-profile && cmake --build build-profile --target DataTransformPro -- -j4
```

Builds `build-profile/DataTransformPro` with `RelWithDebInfo` — optimized codegen close to a
real build, but keeps `-g` debug symbols so profiler stacks resolve function/line info instead
of bare addresses. No sanitizer attached.

Run the binary (`script/profiling/run_profiling.sh`, from the repo root), then sample it while driving the UI (load a large CSV, scroll a string column,
run stats on a high-cardinality string column — that's what exercises the app's actual hot
paths, as opposed to idle time in the event loop):
```sh
sudo dtrace -x ustackframes=100 -n 'profile-997 /pid == <PID>/ { @[ustack()] = count(); }' -o out.stacks
```
#### CLion
- Run > Attach Profiler to Process > DTrace option
- Do some things inside UI and shut it down.
- Export Dtrace in CLion to file
- Pass to Claude for Review

## Known rough edges

- `DataTransformPro`'s `check_include_guards` step fails the build if any header under `src/` is
  missing a `DTP_`-prefixed include guard — see `BAD_INCLUDE_GUARDS.txt` for offenders
  (the check writes it to the repo root only when it fails).
