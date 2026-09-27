#ifndef DTP_IOGLOBAL_H
#define DTP_IOGLOBAL_H
#include "core/Global.h"

#ifndef DTP_WINDOWS
#include <pwd.h>
#include <unistd.h>
#endif
#include <string>
#include <vector>
#include <filesystem>
#include <locale>  // tolower

namespace dtp {

constexpr std::string_view DIR_DTP = ".DataTransformPro";

constexpr std::string_view DIR_WORKSPACE = "workspace";

// inside all TOML files for future proofing
constexpr std::string_view DATA_VERSION_TAG = "version";

constexpr unsigned short DATA_VERSION = 1;

// APLICATION CONF PROPERTIES
constexpr std::string_view APP_CONFIG_FILE = "application.conf";
constexpr std::string_view CONFIG_FILE_EXTENSION = ".conf";
constexpr std::string_view PREFERENCE_FILE = "preference.json";

constexpr std::string_view THEMES_DIR = "themes";
constexpr std::string_view THEME_FILE_EXT = ".theme";

constexpr std::string_view CSV_EXTENSION = "csv";
constexpr std::string_view TSV_EXTENSION = "tsv";

constexpr char DELIM_COMMA = ',';
constexpr char DELIM_TAB = '\t';
constexpr char DELIM_PIPE = '|';

constexpr std::string_view DELIM_COMMA_STR = ",";
constexpr std::string_view DELIM_TAB_STR = "\t";
constexpr std::string_view DELIM_PIPE_STR = "|";

void sampleFile(const std::filesystem::path& path, size32 linesToRead, std::vector<std::string>& lines);

// BAD VALUES
inline constexpr unsigned short BAD_VERSION = 6666;

std::string homeDirectory();

// Construct-on-first-use: many translation units create a file-scope static spdlog
// logger initialized from these paths, so a plain dynamically-initialized global here
// would risk being read before its own initializer ran (static init order fiasco).
const std::string& LOG_FILE();

const std::string& FATAL_ERROR_LOG_FILE();

// Scratch file crashHandler() (CrashHelper.cpp) writes a raw, unsymbolicated backtrace to from
// inside the signal handler (async-signal-safe: raw addresses only, no allocation). The
// relaunched --crash-report process (main.cpp) resolves and appends it to FATAL_ERROR_LOG_FILE(),
// then deletes it.
const std::string& CRASH_RAW_DUMP_FILE();

}  // namespace dtp

#endif
