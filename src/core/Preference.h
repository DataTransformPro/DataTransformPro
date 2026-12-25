#ifndef DTP_PREFERENCE_H
#define DTP_PREFERENCE_H
#include <string_view>

namespace dtp {

// CATEGORIES

inline constexpr std::string_view PREF_CAT_DATA_PROCESS = "dataProcess";
inline constexpr std::string_view PREF_CAT_DISPLAY = "display";

// FIELDS
inline constexpr std::string_view PREF_FIELD_STRIP_QUOTES = "stripQuotes";
inline constexpr std::string_view PREF_FIELD_DELIM = "fieldDelimiter";
inline constexpr std::string_view PREF_FIELD_LINE_DELIM = "lineDelimiter";
inline constexpr std::string_view PREF_FIELD_DATE_FORMAT = "dateFormat";
inline constexpr std::string_view PREF_FIELD_SHOW_QUOTES = "showQuotes";

// UI
inline constexpr std::string_view PREF_FIELD_THEME = "theme";

inline constexpr std::string_view PREF_FIELD_COLOUR_ROWNUM = "rownumColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_INT = "integerColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_REAL = "realColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_STRING = "stringColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_BOOL = "boolColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_CATEGORY = "categoryColour";
inline constexpr std::string_view PREF_FIELD_COLOUR_DATE = "dateColour";

// default column type colours, used by defaultPreferences() and as fallbacks when a preference is missing
inline constexpr std::string_view PREF_DEFAULT_COLOUR_ROWNUM = "#89ab8e";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_INT = "#636363";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_REAL = "#636363";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_STRING = "#ab8bb5";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_BOOL = "#636363";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_CATEGORY = "#90b0e6";
inline constexpr std::string_view PREF_DEFAULT_COLOUR_DATE = "#6c30b8";

// fonts
inline constexpr std::string_view PREF_FIELD_FONT_GLOBAL = "fontGlobal";
inline constexpr std::string_view PREF_FIELD_FONT_COLUMN = "fontColumn";
inline constexpr std::string_view PREF_FIELD_FONT_COLUMN_HEADER = "fontColumnHeader";
inline constexpr std::string_view PREF_FIELD_FONT_SCRIPT = "fontScript";
inline constexpr std::string_view PREF_FIELD_FONT_REPORT = "fontReport";

inline constexpr std::string_view PREF_FIELD_FONT_GLOBAL_SIZE = "fontGlobalSize";
inline constexpr std::string_view PREF_FIELD_FONT_COLUMN_SIZE = "fontColumnSize";
inline constexpr std::string_view PREF_FIELD_FONT_COLUMN_HEADER_SIZE = "fontColumnHeaderSize";
inline constexpr std::string_view PREF_FIELD_FONT_SCRIPT_SIZE = "fontScriptSize";
inline constexpr std::string_view PREF_FIELD_FONT_REPORT_SIZE = "fontReportSize";

}  // namespace dtp

#endif
