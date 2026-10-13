#include "DefaultPreference.h"

#include "core/DateParser.h"
#include "core/Preference.h"
#include "DefaultTheme.h"

namespace dtp {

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

    const UserPreferencePtr boolColour =
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_BOOL, PREF_CAT_DISPLAY, "Boolean variable colour", "#8795f2", uiDomains, UserPreferenceType::Colour);
    list->addPreference(boolColour);

    const UserPreferencePtr categoryColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_CATEGORY, PREF_CAT_DISPLAY, "Categorical variable colour",
                                                                              "#1c6b1c", uiDomains, UserPreferenceType::Colour);
    list->addPreference(categoryColour);

    const UserPreferencePtr intColour =
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_INT, PREF_CAT_DISPLAY, "Integer variable colour", "#6b6b67", uiDomains, UserPreferenceType::Colour);
    list->addPreference(intColour);

    const UserPreferencePtr realColour =
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_REAL, PREF_CAT_DISPLAY, "Real variable colour", "#6b6b67", uiDomains, UserPreferenceType::Colour);
    list->addPreference(realColour);

    const UserPreferencePtr rownumColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_ROWNUM, PREF_CAT_DISPLAY, "Row Index variable colour", "#89ab8e",
                                                                            uiDomains, UserPreferenceType::Colour);
    list->addPreference(rownumColour);

    const UserPreferencePtr stringColour = std::make_shared<UserPreference>(PREF_FIELD_COLOUR_STRING, PREF_CAT_DISPLAY, "String variable colour", "#ab2cab",
                                                                            uiDomains, UserPreferenceType::Colour);
    list->addPreference(stringColour);

    const UserPreferencePtr dateColour =
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_DATE, PREF_CAT_DISPLAY, "Date variable colour", "#a380d1", uiDomains, UserPreferenceType::Colour);
    list->addPreference(dateColour);

    const UserPreferencePtr theme =
        std::make_shared<UserPreference>(PREF_FIELD_THEME, PREF_CAT_DISPLAY, "Theme", DARK_THEME_ID, uiDomains, UserPreferenceType::String);
    list->addPreference(theme);

    return list;
}

}  // namespace dtp
