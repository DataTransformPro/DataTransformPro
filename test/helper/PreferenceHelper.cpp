#include "PreferenceHelper.h"
#include "core/Preference.h"

namespace dtp {

static const std::vector<std::string> dataDomains = {"load", "field"};
static const std::vector<std::string> dateDomains = {"date", "format"};

namespace {
UserPreferencePtr makeDateFormatPref(const std::string& label, const std::string& fmt) {
    return std::make_shared<UserPreference>(PREF_FIELD_DATE_FORMAT, PREF_CAT_DATA_PROCESS, label, fmt, dateDomains, UserPreferenceType::String);
}

UserPreferencePtr makeDelimiterPref(const std::string& delim) {
    return std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "Field Delimiter", delim, dataDomains, UserPreferenceType::String);
}

UserPreferencePtr makeStripQuotesPref() {
    return std::make_shared<UserPreference>(PREF_FIELD_STRIP_QUOTES, PREF_CAT_DATA_PROCESS, "strip quotes", "true", dataDomains, UserPreferenceType::Boolean);
}
}  // namespace

UserPreferenceListPtr standardPreferences() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();

    list->addPreference(makeDateFormatPref("Date format", "dd-MM-yyyy"));
    list->addPreference(makeDelimiterPref(","));
    list->addPreference(makeStripQuotesPref());

    return list;
}

UserPreferenceListPtr globalPreferences() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();

    list->addPreference(makeDateFormatPref("Date format", "dd-MM-yyyy"));
    list->addPreference(makeDelimiterPref("|"));
    list->addPreference(makeStripQuotesPref());

    return list;
}

UserPreferenceListPtr localPreferences() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();

    list->addPreference(makeDateFormatPref("Year format", "yyyy"));
    list->addPreference(makeDelimiterPref(","));

    return list;
}

UserPreferenceListPtr stripQuotesPref() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();
    list->addPreference(makeStripQuotesPref());
    list->addPreference(makeDelimiterPref(","));
    return list;
}

UserPreferenceListPtr dateFormatPref(const std::string& fmt) {
    UserPreferenceListPtr list = stripQuotesPref();
    list->addPreference(makeDateFormatPref("Date Format", fmt));
    return list;
}

}  // namespace dtp
