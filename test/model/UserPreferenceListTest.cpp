#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "core/Preference.h"
#include "helper/PreferenceHelper.h"
#include "model/UserPreference.h"
#include "model/UserPreferenceList.h"
#include "model/SaveException.h"

#include <fstream>

using namespace dtp;

TEST_CASE("UserPreferenceList - basic", "[UserPreferenceList]") {
    UserPreferenceList list;

    std::vector<std::string> dateDomains = {"date", "format"};
    UserPreferencePtr dateFormat =
        std::make_shared<UserPreference>("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", dateDomains, UserPreferenceType::String);
    list.addPreference(dateFormat);

    std::vector<std::string> textDomains = {"useTabs", "format"};
    UserPreferencePtr tabFormat = std::make_shared<UserPreference>("Use Tabs", "UI", "Tabs or Spaces", "true", textDomains, UserPreferenceType::Boolean);
    list.addPreference(tabFormat);

    std::set<std::string> cats = list.categories();
    REQUIRE(cats.size() == 2);

    std::set<std::string> all = list.domains();
    REQUIRE(all.size() == 3);

    std::vector<UserPreferencePtr> prefs = list.preferences();
    REQUIRE(prefs.size() == 2);
}

TEST_CASE("UserPreferenceList - merge local override", "[UserPreferenceList]") {
    UserPreferenceListPtr global = globalPreferences();  // 3 prefs
    UserPreferenceListPtr local = localPreferences();    // 2 prefs

    REQUIRE(local->size() == 2);
    local->merge(*global, Merge::LOCAL_OVERRIDES);
    REQUIRE(local->size() == 3);

    UserPreferencePtr pref = local->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM);
    REQUIRE(pref->value() == ",");

    UserPreferencePtr stripQuotes = local->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_STRIP_QUOTES);
    REQUIRE(stripQuotes != nullptr);
    REQUIRE(stripQuotes->value() == "true");
}

TEST_CASE("UserPreferenceList - merge global override", "[UserPreferenceList]") {
    UserPreferenceListPtr global = globalPreferences();
    UserPreferenceListPtr local = localPreferences();

    REQUIRE(local->size() == 2);
    local->merge(*global, Merge::GLOBAL_OVERRIDES);
    REQUIRE(local->size() == 3);

    UserPreferencePtr pref = local->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DELIM);
    REQUIRE(pref->value() == "|");  // global value

    UserPreferencePtr stripQuotes = local->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_STRIP_QUOTES);
    REQUIRE(stripQuotes != nullptr);
    REQUIRE(stripQuotes->value() == "true");
}

TEST_CASE("UserPreferenceList - update preference", "[UserPreferenceList]") {
    UserPreferenceList list;

    std::string name = "Date Format";
    std::string category = "Formatting";
    std::vector<std::string> dateDomains = {"date", "format"};
    UserPreferencePtr dateFormat = std::make_shared<UserPreference>(name, category, "Date Look", "dd-MM-yyyy", dateDomains, UserPreferenceType::String);
    list.addPreference(dateFormat);

    UserPreferencePtr updated = std::make_shared<UserPreference>(name, category, "Date Look", "yyyy-MM-dd", dateDomains, UserPreferenceType::String);

    list.updatePreference(updated);

    // see if updated
    UserPreferencePtr check = list.preference(category, name);
    REQUIRE(check->value() == "yyyy-MM-dd");
}

TEST_CASE("UserPreferenceList - domain", "[UserPreferenceList]") {
    UserPreferenceList list;

    std::vector<std::string> dateDomains = {"date", "format"};
    UserPreferencePtr dateFormat =
        std::make_shared<UserPreference>("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", dateDomains, UserPreferenceType::String);
    list.addPreference(dateFormat);

    UserPreferencePtr dateFormat2 =
        std::make_shared<UserPreference>("Date Format 2", "Formatting", "Date Look 2", "dd-MMM-yyyy", dateDomains, UserPreferenceType::String);
    list.addPreference(dateFormat2);

    std::vector<std::string> textDomains = {"useTabs", "format"};
    UserPreferencePtr tabFormat =
        std::make_shared<UserPreference>("Use Tabs", "Formatting", "Tabs or Spaces", "true", textDomains, UserPreferenceType::Boolean);
    list.addPreference(tabFormat);

    std::vector<UserPreferencePtr> datePrefs = list.domain("date");
    REQUIRE(datePrefs.size() == 2);

    REQUIRE(datePrefs.at(0)->name() == "Date Format");
    REQUIRE(datePrefs.at(1)->name() == "Date Format 2");

    std::vector<UserPreferencePtr> formatPrefs = list.domain("format");
    REQUIRE(formatPrefs.size() == 3);

    REQUIRE(formatPrefs.at(0)->name() == "Date Format");
    REQUIRE(formatPrefs.at(1)->name() == "Date Format 2");
    REQUIRE(formatPrefs.at(2)->name() == "Use Tabs");
}

TEST_CASE("UserPreferenceList - save and load", "[UserPreferenceList]") {
    UserPreferenceList list;

    std::vector<std::string> dateDomains = {"date", "format"};
    UserPreferencePtr dateFormat =
        std::make_shared<UserPreference>("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", dateDomains, UserPreferenceType::String);
    list.addPreference(dateFormat);

    std::vector<std::string> textDomains = {"useTabs", "format"};
    UserPreferencePtr tabFormat = std::make_shared<UserPreference>("Use Tabs", "Formatting", "Tabs or Spaces", "true", textDomains, UserPreferenceType::String);
    list.addPreference(tabFormat);

    nlohmann::ordered_json obj;
    constexpr std::string dir = "temp/";
    std::filesystem::path path(dir);
    path /= "userPrefList.json";
    list.save(path);

    UserPreferenceList list2;
    list2.load(path);

    REQUIRE(list.preferences().size() == list2.preferences().size());
    REQUIRE(list.domains().size() == list2.domains().size());
    REQUIRE(list.categories().size() == list2.categories().size());

    std::filesystem::remove(path.string());
}

TEST_CASE("UserPreferenceList - bad version keeps preferences", "[UserPreferenceList]") {
    UserPreferenceList list;
    std::vector<std::string> domains = {"date"};
    list.addPreference(std::make_shared<UserPreference>("Date Format", "Formatting", "Date Look", "dd-MM-yyyy", domains, UserPreferenceType::String));

    std::filesystem::path path("temp/userPrefListVersion.json");
    list.save(path);

    std::ifstream in(path);
    nlohmann::ordered_json jsonObj = nlohmann::ordered_json::parse(in);
    in.close();

    // numeric, non-numeric and missing versions must only warn, not fall back to defaults
    std::vector<nlohmann::ordered_json> versions = {2, "abc", nullptr};
    for (const auto& version : versions) {
        if (version.is_null()) {
            jsonObj.erase("version");
        } else {
            jsonObj["version"] = version;
        }
        std::ofstream out(path);
        out << jsonObj;
        out.close();

        UserPreferenceList loaded;
        loaded.load(path);
        REQUIRE(loaded.size() == 1);
        REQUIRE(loaded.preference("Formatting", "Date Format") != nullptr);
    }

    std::filesystem::remove(path);
}

TEST_CASE("UserPreferenceList - save to missing directory throws", "[UserPreferenceList]") {
    UserPreferenceList list;
    REQUIRE_THROWS_AS(list.save("temp/no_such_dir/userPrefList.json"), SaveException);
}
