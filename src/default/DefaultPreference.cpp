#include "DefaultPreference.h"

#include "core/DateParser.h"
#include "core/Preference.h"
#include "DefaultTheme.h"

namespace dtp {

// hardcoded rather than QFontDatabase: defaultPreferences() may run without a QGuiApplication
#ifdef DTP_OSX
constexpr std::string_view DEFAULT_FONT_FAMILY = "Helvetica Neue";
constexpr std::string_view DEFAULT_FIXED_FONT_FAMILY = "Menlo";
#elif defined(DTP_WINDOWS)
constexpr std::string_view DEFAULT_FONT_FAMILY = "Segoe UI";
constexpr std::string_view DEFAULT_FIXED_FONT_FAMILY = "Consolas";
#else
constexpr std::string_view DEFAULT_FONT_FAMILY = "DejaVu Sans";
constexpr std::string_view DEFAULT_FIXED_FONT_FAMILY = "DejaVu Sans Mono";
#endif

UserPreferenceListPtr defaultPreferences() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();

    std::vector<std::string> dataDomains = {"data", "load"};
    const UserPreferencePtr delim =
        std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "Field Delimiter", ",", dataDomains, UserPreferenceType::String);
    list->addPreference(delim);

    std::vector<std::string> textDomains = {"string", "format", "display"};
    const UserPreferencePtr quotes = std::make_shared<UserPreference>(PREF_FIELD_STRIP_QUOTES, PREF_CAT_DATA_PROCESS, "Strip Quotes from Strings", "true",
                                                                      textDomains, UserPreferenceType::Boolean);
    list->addPreference(quotes);

    std::string dateFormat = getSystemDateFormat();
    std::vector<std::string> dateDomains = {"date", "load", "format"};

    const UserPreferencePtr date =
        std::make_shared<UserPreference>(PREF_FIELD_DATE_FORMAT, PREF_CAT_DATA_PROCESS, "Date Format", dateFormat, dateDomains, UserPreferenceType::String);
    list->addPreference(date);

    const UserPreferencePtr showQuotes =
        std::make_shared<UserPreference>(PREF_FIELD_SHOW_QUOTES, PREF_CAT_DISPLAY, "Show Quotes", "true", textDomains, UserPreferenceType::Boolean);
    list->addPreference(showQuotes);

    // UI
    std::vector<std::string> uiDomains = {"colour", "UI", "display"};

    const UserPreferencePtr boolColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_BOOL, PREF_CAT_DISPLAY, "Boolean variable colour",
                                                                          PREF_DEFAULT_COLOUR_BOOL, uiDomains, UserPreferenceType::Colour);
    list->addPreference(boolColour);

    const UserPreferencePtr categoryColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_CATEGORY, PREF_CAT_DISPLAY, "Categorical variable colour",
                                                                              PREF_DEFAULT_COLOUR_CATEGORY, uiDomains, UserPreferenceType::Colour);
    list->addPreference(categoryColour);

    const UserPreferencePtr intColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_INT, PREF_CAT_DISPLAY, "Integer variable colour",
                                                                         PREF_DEFAULT_COLOUR_INT, uiDomains, UserPreferenceType::Colour);
    list->addPreference(intColour);

    const UserPreferencePtr realColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_REAL, PREF_CAT_DISPLAY, "Real variable colour",
                                                                          PREF_DEFAULT_COLOUR_REAL, uiDomains, UserPreferenceType::Colour);
    list->addPreference(realColour);

    const UserPreferencePtr rownumColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_ROWNUM, PREF_CAT_DISPLAY, "Row Index variable colour",
                                                                            PREF_DEFAULT_COLOUR_ROWNUM, uiDomains, UserPreferenceType::Colour);
    list->addPreference(rownumColour);

    const UserPreferencePtr stringColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_STRING, PREF_CAT_DISPLAY, "String variable colour",
                                                                            PREF_DEFAULT_COLOUR_STRING, uiDomains, UserPreferenceType::Colour);
    list->addPreference(stringColour);

    const UserPreferencePtr dateColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_DATE, PREF_CAT_DISPLAY, "Date variable colour",
                                                                          PREF_DEFAULT_COLOUR_DATE, uiDomains, UserPreferenceType::Colour);
    list->addPreference(dateColour);

    const UserPreferencePtr theme =
        std::make_shared<UserPreference>(PREF_FIELD_THEME, PREF_CAT_DISPLAY, "Theme", DARK_THEME_ID, uiDomains, UserPreferenceType::String);
    list->addPreference(theme);

    // fonts
    std::vector<std::string> fontDomains = {"font", "UI", "display"};

    const UserPreferencePtr fontGlobal = std::make_shared<UserPreference>(PREF_FIELD_FONT_GLOBAL, PREF_CAT_DISPLAY, "Application font", DEFAULT_FONT_FAMILY,
                                                                          fontDomains, UserPreferenceType::String);
    list->addPreference(fontGlobal);

    const UserPreferencePtr fontGlobalSize = std::make_shared<UserPreference>(PREF_FIELD_FONT_GLOBAL_SIZE, PREF_CAT_DISPLAY, "Application font size", "13",
                                                                              fontDomains, UserPreferenceType::Integer);
    list->addPreference(fontGlobalSize);

    const UserPreferencePtr fontColumn = std::make_shared<UserPreference>(PREF_FIELD_FONT_COLUMN, PREF_CAT_DISPLAY, "Column font", DEFAULT_FIXED_FONT_FAMILY,
                                                                          fontDomains, UserPreferenceType::String);
    list->addPreference(fontColumn);

    const UserPreferencePtr fontColumnSize =
        std::make_shared<UserPreference>(PREF_FIELD_FONT_COLUMN_SIZE, PREF_CAT_DISPLAY, "Column font size", "13", fontDomains, UserPreferenceType::Integer);
    list->addPreference(fontColumnSize);

    const UserPreferencePtr fontColumnHeader = std::make_shared<UserPreference>(PREF_FIELD_FONT_COLUMN_HEADER, PREF_CAT_DISPLAY, "Column header font",
                                                                                DEFAULT_FONT_FAMILY, fontDomains, UserPreferenceType::String);
    list->addPreference(fontColumnHeader);

    const UserPreferencePtr fontColumnHeaderSize = std::make_shared<UserPreference>(PREF_FIELD_FONT_COLUMN_HEADER_SIZE, PREF_CAT_DISPLAY,
                                                                                    "Column header font size", "13", fontDomains, UserPreferenceType::Integer);
    list->addPreference(fontColumnHeaderSize);

    const UserPreferencePtr fontScript = std::make_shared<UserPreference>(PREF_FIELD_FONT_SCRIPT, PREF_CAT_DISPLAY, "Script font (fixed width)",
                                                                          DEFAULT_FIXED_FONT_FAMILY, fontDomains, UserPreferenceType::String);
    list->addPreference(fontScript);

    const UserPreferencePtr fontScriptSize =
        std::make_shared<UserPreference>(PREF_FIELD_FONT_SCRIPT_SIZE, PREF_CAT_DISPLAY, "Script font size", "12", fontDomains, UserPreferenceType::Integer);
    list->addPreference(fontScriptSize);

    const UserPreferencePtr fontReport =
        std::make_shared<UserPreference>(PREF_FIELD_FONT_REPORT, PREF_CAT_DISPLAY, "Report font", DEFAULT_FONT_FAMILY, fontDomains, UserPreferenceType::String);
    list->addPreference(fontReport);

    const UserPreferencePtr fontReportSize =
        std::make_shared<UserPreference>(PREF_FIELD_FONT_REPORT_SIZE, PREF_CAT_DISPLAY, "Report font size", "13", fontDomains, UserPreferenceType::Integer);
    list->addPreference(fontReportSize);

    return list;
}

}  // namespace dtp
