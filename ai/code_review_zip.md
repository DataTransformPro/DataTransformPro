# Code review zip rules

Rules for creating the zip file uploaded for code review. `script/cleanup/create_code_review_zip.py`
implements them: change both together.

```sh
python3 script/cleanup/create_code_review_zip.py --dry-run   # list the files only
python3 script/cleanup/create_code_review_zip.py
```

All paths are relative to the repo root. Only files tracked by Git are included, with their current
content on disk, so uncommitted edits are included. The script warns about untracked files that match
the rules: `git add` them to include them.

## Include

- `src/`
- `test/`
- `tool/`
- `cmake/`
- `script/`
- `performance/`
- `ai/`
- `data/` - test fixtures, up to 1 MB per file
- `design/*.md`, `design/*.txt`
- `library_license/`
- `image/image.qrc`
- `CMakeLists.txt`, `CLAUDE.md`, `README.md`, `SETUP.md`, `LICENSE`
- `.clang-format`, `.gitattributes`, `.gitignore`
- `REVIEW_CONTEXT.md` - generated, see below

## Exclude

- `include/` - third-party headers
- `test/regression/` - out of date, see `CLAUDE.md`
- `data/` files over 1 MB
- binary files of any type, detected by content (a NUL byte in the first 8 KB)
- everything not listed under Include

## Output

A zip file in the repo base directory (ignored by Git) named:

```
dtp_code_review_YYYY_MM_DD_HH_MM_SS.zip
```

## REVIEW_CONTEXT.md

The script generates this file at the top level of the zip. It contains the commit, the branch, any
uncommitted files, the `data/` files left out for size, and a copy of the "Reviewer notes" section below.
Update that section when a known problem is fixed or found.

## Reviewer notes

### Goal

Assess the project: correctness, memory and thread safety, responsiveness on multi-GB CSV files,
architecture and test coverage. Read `CLAUDE.md` first: it holds the architecture and the coding conventions.

### Known problems - do not report these

- `Transform::execute()` is unfinished and returns `nullptr`.
- `TransformQtModel::dropMimeData()` is unfinished and does not add a step.
- 12 tests in `TransformTest`, `SingleRunTest`, `RunHistoryTest` and `TransformQtModelTest` fail because of
  these two functions.
- The `Regression` target does not link. Its sources (`test/regression/`) are not in this zip.

### Not in this zip

- `plugin_api`: the plugin interfaces (namespace `api`), a separate private repo. See `CMakeLists.txt` for the
  version. Do not guess the interface definitions.
- `include/`: spdlog 1.17.0 (with bundled fmt 12.1.0) and stduuid (`uuid.h`).
- Qt, nlohmann_json, cpptrace and Catch2: see `CMakeLists.txt` for the versions.
- Images, except the resource list `image/image.qrc`.

`src/ext/` is third-party code: do not review it.
