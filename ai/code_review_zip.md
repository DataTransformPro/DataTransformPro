# Code review zip rules

Rules for creating the zip file uploaded for code review.

## Include

- `src/`
- `test/`
- `include/`
- `performance/`
- `ai/`
- `CLAUDE.md`
- `README.md`
- `CMakeLists.txt`
- `script/*/run_*.sh`
- `script/*/build_*.sh`

## Exclude

- `build-*/` directories
- `log/`
- `temp/`
- `tool/`
- `data/`
- `design/`
- `image/`
- `cmake/`
- `.nanocoder/`
- `.claude/`
- binaries (any file type)

## Output

A zip file in the repo base directory named:

```
dtp_code_review_YYYY_MM_DD_HH_MM_SS.zip
```
