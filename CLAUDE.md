# CLAUDE.md

Guidance for Claude Code when working in this repo.

## What this is

DataTransformPro: Qt6/C++20 desktop app for loading, viewing, transforming large tabular/CSV
files. Built around a `DataFrame` model backed by a memory-mapped CSV reader (`MemoryMap`) so
multi-GB files open/scroll without loading fully into RAM.

## Philosophy

Responsiveness on multi-GB CSVs; low memory usage; predictable behaviour over clever
optimizations; clear C++20 over template metaprogramming; small incremental changes over
rewrites; stable APIs; cross-platform (OSX/Windows 10+/Linux) design, though macOS is the only
active dev platform.

## AI Working Rules

- Read this file before changing code.
- Prefer modifying existing code over new abstractions; keep patches minimal.
- Preserve existing architecture/naming; don't rewrite or reformat unrelated code.
- No new dependencies unless explicitly requested.
- Ask before architectural changes.
- Search for existing implementations before adding classes/helpers — never assume an API exists.

## Coding Conventions

- RAII.
- No raw new/delete.
- `std::filesystem` over Qt APIs where Qt isn't required.
- Const correctness.
- Early returns.
- Keep functions focused.
- Avoid unnecessary virtual interfaces.
- An abstract class should have a protected constructor.
- `std::` prefix on all std types.
- String constants must be `constexpr std::string_view` where possible (`inline constexpr` in headers), never
  `const char*`, `constexpr char*` or `const std::string`. Use `constexpr const char*` only when an API needs a
  null-terminated string. Non-string constants: `constexpr` with their own type. Apply to new/modified code;
  don't convert existing constants unless asked.
- Use simplest form of sort function wherever possible. If necessary, sort with C++20 ranges. `std::ranges::sort(range, comparator, projection)`, e.g.
  `std::ranges::sort(points, {}, &Point::x)`.

Namespace — all code in `src/` (except `main.cpp` and third-party `src/ext/`) lives in `namespace dtp`:
- Open `namespace dtp {` after the includes, close with `}  // namespace dtp`; includes stay outside.
- Sub-namespaces nest (`dtp::strutil`, `dtp::csv`, `dtp::tree`, `dtp::combo`).
- Keep at global scope: uic `namespace Ui { class X; }` forward decls (inside `QT_BEGIN/END_NAMESPACE`),
  `Q_DECLARE_METATYPE(dtp::...)` (qualified), forward decls of `plugin_api` interfaces (global,
  separate repo), and C globals like `extern char** environ`. Promoted widgets in `.ui` files use
  the qualified class name (`dtp::WorkspaceTree`).
- `using namespace dtp;` only in `.cpp` files (tests, tools, `main.cpp`), never in headers. Test/tool
  headers and their paired `.cpp` are wrapped in `dtp` instead.

Special members — for every class added/modified, verify copy/move ctors and assignment are
correct, not just declared:
- Move ctor param must be `T&&`, not `const T&&` (the latter is a rare, distinct overload).
- `= default` can be silently deleted if a base/member blocks it, with no error unless
  `-Wdefaulted-function-deleted` is on. Check `std::is_move_constructible_v<T>` /
  `std::is_copy_constructible_v<T>` when movability matters.
- Decide all four consistently (e.g. delete all four for non-copyable/non-movable types like
  `Message`) rather than mixing defaulted/deleted without a documented reason.

## Null Pointer / Error Checks

- Flag `v.erase(pos)` on a `std::vector` that may be empty; suggest range-erase instead.
- After `static_cast`/`dynamic_cast`, check for null.

## Common Task Entry Points

- Loading CSV: `MemoryMap`, `FastParser`, `DataFrameLoader`
- Preference bugs: `UserPreferenceList`, `PreferenceDialog`
- Workspace: `Workspace`, `FileController`
- Plugins: `PluginLibrary`
- Statistics: `math/`, `StatisticsThread`
- Reports: `ReportController`, `ReportGenerator`, `model/Report`
- Crash handling: `system/CrashHelper`, `main.cpp`

## Testing Expectations

- Run existing tests when modifying/adding code; don't fix failing tests without asking.
- Dialogs → build matching `RunXXXDialog` harness (e.g. `RunFieldAnalyzerDialog`) and verify
  manually — these are visual harnesses; compiling is the bar.
- Plugins → run `UnitTests [PluginLibrary]` (`[SamplePlugins]` for just the dummy-plugin cases).
- Don't mark work complete unless relevant tests compile.
- Keep Catch2 test-case names (`TEST_CASE` first arg, `TEST_CASE_METHOD` second) ≤ 64 chars — longer
  names make `UnitTests` fail under CLion's Catch runner while `./UnitTests`/`ctest` still pass.
  Shorten by rewording, not truncating.

## Build

CMake + Qt6 6.11–6.12 (Core, Gui, Widgets, Test) + nlohmann_json (`find_package`) + cpptrace + Catch2 +
plugin_api (FetchContent). spdlog has no `find_package` — it's picked up from the system include path
(Homebrew). C++20. AUTOMOC/AUTORCC/AUTOUIC on. Platform macros: `DTP_OSX`/`DTP_WINDOWS`/`DTP_LINUX`;
`REPO_DIR` = source root (tests use it for fixtures).

```sh
script/cleanup/refresh_cmake.sh        # rm -rf build && mkdir build && cd build && cmake .. (-G Ninja on Linux)
cmake --build build-debug --target <target> -- -j4
```

Build dirs: `build`, `build-debug` (ASan, has dev data — prefer this), `cmake-build-release`
(CLion).

`LOG_FILE()` etc. (`src/io/Directory.cpp`) resolve to `<cwd>/log/...` — run from the repo/build root so logs land in `log/`.
Inside a macOS `.app` bundle they resolve to `~/Library/Logs/DataTransformPro/` (Finder starts apps with cwd `/`).
In a Windows install (`installed.marker` next to the exe) they resolve to `%LOCALAPPDATA%\DataTransformPro\log\`.

Key targets:
- `DataTransformPro` — the app.
- `RunFieldAnalyzerDialog`/`RunPluginDialog`/`RunChoosePluginDialog`/`RunPreferenceDialog`/`ThreadRunner`
  — standalone dialog/concurrency harnesses (sources in `test/dialog/`). `RunPluginDialog --samples`
  shows the sample plugins instead of the real ones.
- `SamplePlugins` — macOS only; builds dummy plugin dylibs into `test/samplePlugins/` (see Sample
  plugins below). `UnitTests`, `RunPluginDialog` and `RunChoosePluginDialog` depend on it.
- `UnitTests` — full Catch2 suite.
- `Regression` — Qt UI/app regression tests.
- `PreferenceFileGenerator` — fast-iteration target, skips `PROJECT_SOURCES`.
- `KDE` — standalone kernel density estimator executable (`test/main_kde.cpp`).
- `check_include_guards` — runs before `DataTransformPro`; fails unless every header under `src/` uses
  a `DTP_`-prefixed include guard (`script/cleanup/check_include_guard.sh`).
- `coverage` — only with `-DENABLE_COVERAGE=ON`; use `script/test_coverage/run_coverage.sh`.
- `perf_report` — only with `-DENABLE_PERF_TESTS=ON`, in `build-profile` (never ASan/Debug). Runs
  `PerfDataGenerator` (deterministic CSVs in `DTP_PERF_DATA_DIR`, up to 10 GB; `-DDTP_PERF_LARGE=OFF` stops at 1 GB; files >= 1 GB are deleted after the run unless `-DDTP_PERF_CLEANUP=OFF`),
  `LoadBenchmark` once per file, then `PerfReport` → `performance/<os>_load_perf_report.html` (`osx_`/`windows_`/`linux_` prefix).
  Sources in `test/perf/`, driver `cmake/RunPerf.cmake`. CTest: `ctest -C Perf -L perf`.
- `dmg` — macOS only, Release/RelWithDebInfo; `cmake/MakeDmg.cmake` assembles, signs and packages the `.app` →
  `<build dir>/DataTransformPro-<version>-macos-<arch>.dmg`. It bundles only the Qt plugins listed in that script.
  Signing/notarization: `DTP_CODESIGN_IDENTITY`, `DTP_NOTARY_PROFILE`.
- `msi` — Windows only, Release/RelWithDebInfo; `cmake/MakeMsi.cmake` + `cmake/DataTransformPro.wxs` (WiX 3.14) →
  `<build dir>/DataTransformPro-<version>-windows-x64.msi`. Needs release plugin DLLs: `DTP_PLUGIN_DIR`.
- Adding/renaming source files → update the target's list in `CMakeLists.txt`.

## Tests

```sh
cd build-debug
cmake --build . --target UnitTests -- -j4
./UnitTests                                  # everything
./UnitTests "[UserPreferenceList]"           # by Catch2 tag
./UnitTests "UserPreferenceList - domain"    # single test case (plain positional arg, not -c)
```

- `-c`/`--section` selects Catch2 sections within already-matched cases — passing a case name to
  `-c` silently runs the whole suite.
- Tests that save/load files need `temp/` in the cwd (e.g. `UserPreferenceListTest`,
  `DataFrameMetadataTest`) — git-ignored, not created by CMake: `mkdir -p build-debug/temp`.
  Missing `temp/` shows up as size-mismatch assertions ("0 == N"), not a file-not-found error,
  since `save()` methods warn-and-no-op if the dir is missing. Others (`WorkspaceTest`, the
  `*ColumnConverterTest` "save and restore" cases) write to `REPO_DIR "/temp"` instead — also
  git-ignored: `mkdir -p temp` in the repo root. Missing, it shows up as filesystem/JSON
  parse-error exceptions.
- Linux: run as `QT_QPA_PLATFORMTHEME=generic ./UnitTests`. The default gtk3 platform theme leaks
  in GTK/Pango/fontconfig, so LeakSanitizer (on in Linux ASan builds) exits 1 even when all tests pass.
- `ctest` from `build-debug` also runs the suite; `./UnitTests` is faster for targeted filtering.

## Architecture

### Layers (`src/`)

- `core/` — `std::filesystem::path`, `Id`/`generateId`, `PubSub`/`Message` (UI-thread-only
  pub-sub), `Hash` (crc32), `StrUtil`, `DateParser`, `Global.h` (`sizeNN` typedefs instead of
  raw int/unsigned).
- `io/Directory.h` — IO constants (file/dir names, delimiters, `LOG_FILE`, `homeDirectory()`,
  `sampleFile`). `homeDirectory()` branches on `DTP_WINDOWS` (`<pwd.h>`/`<unistd.h>` are guarded
  out on Windows; `USERPROFILE`, falling back to `HOMEDRIVE`+`HOMEPATH`, is used instead) — not
  yet build-tested on actual Windows, only compiled logically via the macro branch.
- `default/` — free functions generating defaults: `defaultPreferences()`, `defaultTheme()`/`darkTheme()`/
  `saveDefaultThemes()`, and first-run `createDefaultDirectories()`/`createDefaultConfiguration()`
  (called from `DataTransformPro::loadConfig`, also used by `PreferenceFileGenerator`).
- `math/` — stats/numeric algorithms (mean/min/max/median/sum, KDE, category/date/string, RNG);
  a second unrelated `Hash` (`generateHash`) — collides by name with `core/Hash.h`. No Qt dep.
- `model/`:
  - `dataframe/` — `DataFrame`, `Row`, `Category`,
    `column`, `MemoryMap`+`FastParser` (mmap CSV reader/index), `DataFrameLoader` (async, via
    `DataFrameDataThread`), `DataFrameMetadata`/`ColumnTypeAtomVisitor`,
    `Conversion`/`Tokenizer`.
  - `convert/` — per-type column converters (Date/Boolean/Integer/Real/String/Category) +
    `InputMapping`/`InputConversion` (raw CSV column → typed `DataFrame` column mapping).
  - `Workspace` — owns loaded `DataFrame`s/`FileGroup`s, persists as JSON, tracks preferences/loaders.
  - `UserPreference`/`UserPreferenceList` — see Preferences hierarchy below.
  - `ApplicationConfiguration`, `FileGroup`, `SingleReport`, `Theme`/`DefaultTheme`.
  - `Report` — free functions over `TextDocumentPtr` (`std::shared_ptr<QTextDocument>`): report id /
    source-dataframe id stored on the document, JSON `saveReport`/`loadReport`.
    `ReportCreatedMessage` (pub-sub), `SampleFileReport` (sample `api::FileReport` for plugin previews).
- `controller/` — `FileController` (open/load orchestration, owns the `Workspace`), `GroupController`
  (`FileGroup` create/rename/delete/membership), `ReportController` (report plugin selection and
  generation), `DelimiterAnalyzer`. `WorkspaceTree` delegates logic to these controllers; group/report
  controllers read the workspace via `FileController`.
- `worker/` — `QThread` workers: `DataFrameDataThread`, `StatisticsThread`, `ReportGenerator`; both statistics
  workers compute per-column statistics via the shared `ColumnStatisticsCalculator` free functions.
- `qt/` — widgets/dialogs (`PreferenceDialog`, `FieldDelimiterDialog`, `FieldAnalyzerDialog`,
  `PluginDialog`, `ChoosePluginDialog`, `ThemeDialog`, `DataFrameTab`), `ErrorDialog` (free
  `showWarningDialog`/`showErrorDialog`/`showUnexpectedErrorDialog` that also log), models
  (`qt/model/`: `DataFrameQtModel`, `DataFrameQtSortModel`, `FilterQtModel`, `MemoryMapModel`),
  `PlatformStyle` (applies a theme plus the Windows overrides in `image/windows.qss`; rules in `ai/ui_standard.md`),
  UI helpers (`qt/tree/`, `qt/tab/` (`TabUtil` find/select tab by name or id), `qt/stats/`,
  `qt/widget/` (`ComboHelper`), `qt/algorithm/` (`QtHash` — hash of a `QTextDocument`)).
- `plugin/` — `PluginLibrary` scans its `path()` (ctor arg, defaulting to `pluginPath()` =
  `<exe dir>/plugins`) via `QPluginLoader`; app calls `PluginLibrary::load()`,
  then `loadFrom(userPluginPath())` (`~/.DataTransformPro/plugins`; user plugins must link the bundle's Qt, see `DEVELOPER.md`). `PluginEntry` DTO (`iid`, `implementedInterfaces`, metadata, `handle`).
  Interfaces (`PluginInterface`, `WidgetPluginInterface`, `KernelDensityPluginInterface`) live in
  the separate `plugin_api` repo (FetchContent) — see Plugin interface casting below.
- `system/` — `CrashHelper`: fatal-signal handler + per-thread alt stack (call
  `installThreadAltStack()` at the start of every `QThread::run()`), relaunches the exe with
  `--crash-report` to show a crash dialog, SIGINT/SIGTERM → clean Qt quit via self-pipe. POSIX only:
  under `DTP_WINDOWS` the functions are stubs that report failure, so `main.cpp` falls back to default
  OS handling.
- `app/` — `DataTransformPro` main window.

### Cross-cutting patterns

- **PubSub**: only used in Qt UI thread, never across threads.
- **JSON persistence**: paired `save(nlohmann::ordered_json&)`/`load(...)` (see
  `UserPreference(List)`, `Workspace`, `DataFrameMetadata`) — wrap in try/catch, log via spdlog,
  degrade gracefully rather than throw. Match this for new persistence code.
- **Logging**: each logging TU makes its own `spdlog::basic_logger_mt` sink to `LOG_FILE`.
- **Memory-mapped CSV**: `DataFrame` delegates row/cell access to `MemoryMap`, which indexes
  byte offsets into a `QTemporaryFile` working copy — edits never touch the original until
  explicit save (copy-on-edit). For loading/parsing/quoting bugs, start in `MemoryMap`/
  `FastParser`, not the older in-memory `Atom`/`Loader` path.
- **Plugin interface casting**: plugins are `QObject`s declaring interfaces via
  `Q_DECLARE_INTERFACE` + `Q_INTERFACES(...)`. `qobject_cast<T*>` only succeeds if the class
  listed `T` in `Q_INTERFACES` — it doesn't walk C++ inheritance, so a plugin must list every
  ancestor interface, and the host must probe each interface type explicitly (no enumeration
  API). `Q_PLUGIN_METADATA(... FILE "x.json")` is compiled into the binary at build time — a
  copy of the json next to the built plugin does nothing at runtime; read it back via
  `metaData.value("MetaData").toObject().value("YourKey")`, not the top level.
  `PluginEntry::PluginHandle` is a
  `std::variant<api::PluginInterface*, api::WidgetPluginInterface*, api::KernelDensityPluginInterface*, api::ReportPluginInterface*>` (plugin_api types live in namespace `api`) holding
  the pointer at whichever interface level matched (not sliced to the base) — use
  `std::get_if<T*>(&entry.handle)` for interface-specific methods. `metaCast()` in
  `PluginLibrary.cpp` dispatches on this variant generically (`metaCastImpl` +
  `std::index_sequence`), so a new interface only needs adding to the variant. An unmatched `iid`
  fails to load rather than falling back to the base interface (predictable > clever).
- **Sample plugins** (`test/samplePlugins/`, macOS only): dummy plugins for testing
  `PluginLibrary` and the plugin dialogs without the real plugin repo. Sources/CMake live in
  `test/samplePlugins/src/`; one source per interface (`SampleReportPlugin`, `SampleScriptPlugin`, `SampleWidgetPlugin`,
  `SampleKernelDensityPlugin`) is built several times by `add_sample_plugin()`, which injects
  name/description/version/`api::LicenseStatus` as compile definitions and generates each
  plugin's metadata json from `DTP_PLUGIN_VERSION`. The built dylibs (git-ignored) land directly
  in `test/samplePlugins/` (keep only dylibs there — `load()` logs every other file as "Not a
  plugin"). Current set: 3 report (Valid/Expired/Unlicensed), 1 script, 1 widget, 1 KDE+widget, and
  `sample_unknown_interface` whose `KeyInterface` is unknown so `load()` must skip it — tests
  assert exact counts, so update `PluginLibraryTest.cpp` when adding one. Dylibs inherit the
  building dir's flags: ones from `build-debug` (ASan) only load into ASan hosts — rebuild
  `SamplePlugins` from the matching build dir. Tests load them via
  `PluginLibrary(REPO_DIR "/test/samplePlugins")`.

- **Reports**: `WorkspaceTree` → `ReportController::generateReport(dataFrameId)` → `ChoosePluginDialog`
  (lists `ReportPluginInterface` plugins) → `ReportGenerator` builds an `api::FileReport` from column
  statistics → plugin renders into a parentless `QTextDocument` → `ReportCreatedMessage` published;
  `Workspace` (stores/persists reports keyed by report id) and `WorkspaceTree` (adds a report node)
  subscribe. Each report gets a new id, so one tab per report.

### Preferences hierarchy

Three `UserPreferenceList` levels, each overriding the one below (`Design.md`): global
(`ApplicationConfiguration`) → workspace (`Workspace`) → per-`DataFrame`. Combined via
`UserPreferenceList::merge(other, mode)` — `Merge::LOCAL_OVERRIDES` or `GLOBAL_OVERRIDES`
depending on which side should win. Category/field constants in `src/core/Preference.h`
(`PREF_CAT_*`, `PREF_FIELD_*`).

## Tools
when a `class review` is requested, run `ai/single_class_review.md`.
