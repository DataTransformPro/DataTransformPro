#ifndef DTP_PREFERENCE_H
#define DTP_PREFERENCE_H

namespace dtp {

// CATEGORIES

constexpr const char* PREF_CAT_DATA_PROCESS = "dataProcess";
constexpr const char* PREF_CAT_DISPLAY = "display";

// FIELDS
constexpr const char* PREF_FIELD_STRIP_QUOTES = "stripQuotes";
constexpr const char* PREF_FIELD_DELIM = "fieldDelimiter";
constexpr const char* PREF_FIELD_LINE_DELIM = "lineDelimiter";
constexpr const char* PREF_FIELD_DATE_FORMAT = "dateFormat";
constexpr const char* PREF_FIELD_SHOW_QUOTES = "showQuotes";

// UI
constexpr const char* PREF_FIELD_THEME = "theme";

constexpr const char* PREF_FIELD_COLOUR_ROWNUM = "rownumColour";
constexpr const char* PREF_FIELD_COLOUR_INT = "integerColour";
constexpr const char* PREF_FIELD_COLOUR_REAL = "realColour";
constexpr const char* PREF_FIELD_COLOUR_STRING = "stringColour";
constexpr const char* PREF_FIELD_COLOUR_BOOL = "boolColour";
constexpr const char* PREF_FIELD_COLOUR_CATEGORY = "categoryColour";
constexpr const char* PREF_FIELD_COLOUR_DATE = "dateColour";

// default column type colours, used by defaultPreferences() and as fallbacks when a preference is missing
constexpr const char* PREF_DEFAULT_COLOUR_ROWNUM = "#89ab8e";
constexpr const char* PREF_DEFAULT_COLOUR_INT = "#636363";
constexpr const char* PREF_DEFAULT_COLOUR_REAL = "#636363";
constexpr const char* PREF_DEFAULT_COLOUR_STRING = "#ab8bb5";
constexpr const char* PREF_DEFAULT_COLOUR_BOOL = "#636363";
constexpr const char* PREF_DEFAULT_COLOUR_CATEGORY = "#90b0e6";
constexpr const char* PREF_DEFAULT_COLOUR_DATE = "#6c30b8";

// fonts
constexpr const char* PREF_FIELD_FONT_GLOBAL = "fontGlobal";
constexpr const char* PREF_FIELD_FONT_COLUMN = "fontColumn";
constexpr const char* PREF_FIELD_FONT_COLUMN_HEADER = "fontColumnHeader";
constexpr const char* PREF_FIELD_FONT_SCRIPT = "fontScript";
constexpr const char* PREF_FIELD_FONT_REPORT = "fontReport";

constexpr const char* PREF_FIELD_FONT_GLOBAL_SIZE = "fontGlobalSize";
constexpr const char* PREF_FIELD_FONT_COLUMN_SIZE = "fontColumnSize";
constexpr const char* PREF_FIELD_FONT_COLUMN_HEADER_SIZE = "fontColumnHeaderSize";
constexpr const char* PREF_FIELD_FONT_SCRIPT_SIZE = "fontScriptSize";
constexpr const char* PREF_FIELD_FONT_REPORT_SIZE = "fontReportSize";

}  // namespace dtp

#endif
