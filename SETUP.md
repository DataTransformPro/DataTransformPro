# Setup

Tasks to build DataTransformPro from a clean checkout.

## 1. Prerequisites

- [ ] CMake >= 4.2
- [ ] C++20 compiler
- [ ] Qt6 (`Core`, `Gui`, `Widgets`, `Charts`, `Test`)
- [ ] nlohmann-json >= 3.12.0
- [ ] Boost (headers only)
- [ ] Internet access for first `cmake ..` (fetches `cpptrace` and `Catch2`)

`spdlog` is vendored in `include/spdlog` — no install needed.

## 2. Install dependencies

**macOS**
```sh
brew install qt nlohmann-json boost
brew install catch2
```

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
script/cleanup/refresh_cmake.sh        # wipes ./build and re-runs cmake
cmake --build build --target DataTransformPro -- -j4
```

Prefer `build-debug` for day-to-day work (has `-fsanitize=address`, and existing `data/`/`temp/`):
```sh
cmake --build build-debug --target <target> -- -j4
```

Key targets: `DataTransformPro`, `RunDialog`, `RunPreferenceDialog`, `UnitTests`, `Regression`,
`PreferenceFileGenerator`, `FastAIModel`, `FastAIModel_MemoryMap`, `ThreadRunner`.

## 4. Before running

```sh
mkdir -p build-debug/log build-debug/temp
```

- `log/` and `temp/` are git-ignored and not created by CMake.
- `LOG_FILE` in `src/io/global.h` is a hardcoded absolute path
  (`/Users/smerz/dev/DataTransformPro/log/...`) — edit it if your checkout lives elsewhere.
- Tests that save/load files (e.g. `UserPreferenceListTest`) silently no-op without `temp/`,
  showing up as size-mismatch failures rather than a clear error.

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
of bare addresses. No sanitizer attached. The script also symlinks `data/` and creates `temp/`
so the binary has its usual working directories.

Run the binary, then sample it while driving the UI (load a large CSV, scroll a string column,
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
  missing a `DTP_`-prefixed include guard — see `BAD_INCLUDE_GUARDS.txt` for offenders.
