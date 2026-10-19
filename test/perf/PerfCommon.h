#ifndef DTP_PERFCOMMON_H
#define DTP_PERFCOMMON_H
#include <string_view>

#include "core/Global.h"

namespace dtp::perf {

// Shared between PerfDataGenerator (writes), LoadBenchmark and PerfReport (read).
// Bump GENERATOR_VERSION whenever generated file content changes, so stale files are regenerated.
inline constexpr size32 GENERATOR_VERSION = 1;
inline constexpr size64 GENERATOR_SEED = 20261019;

// <file>.csv -> <file>.csv.meta.json: generator stamp plus the DataFrameMetadata the benchmark needs
inline constexpr std::string_view SIDECAR_SUFFIX = ".meta.json";
// one generated csv path per line, rewritten on every generator run - tells RunPerf.cmake what to benchmark
inline constexpr std::string_view MANIFEST_FILE = "manifest.txt";

// sidecar keys
inline constexpr std::string_view KEY_VERSION = "generatorVersion";
inline constexpr std::string_view KEY_SEED = "seed";
inline constexpr std::string_view KEY_SHAPE = "shape";
inline constexpr std::string_view KEY_TARGET_BYTES = "targetBytes";
inline constexpr std::string_view KEY_BYTES = "bytes";
inline constexpr std::string_view KEY_ROWS = "rows";
inline constexpr std::string_view KEY_DELIMITER = "delimiter";
inline constexpr std::string_view KEY_HAS_HEADER = "hasHeader";
inline constexpr std::string_view KEY_COLUMN_TYPES = "columnTypes";  // ColumnType enum values
inline constexpr std::string_view KEY_DATE_FORMATS = "dateFormats";  // {"<col>": "<format>"}

// files at or above this size go in the report's "large files" section
inline constexpr size64 LARGE_FILE_BYTES = 1000ULL * 1000ULL * 1000ULL;

}  // namespace dtp::perf

#endif
