#include "UserPreferenceList.h"

#include "ApplicationConfiguration.h"

#include <spdlog/sinks/basic_file_sink.h>
#include "core/ContainerHelper.h"
#include "io/Directory.h"
#include <fstream>
#include <algorithm>

#include "core/Preference.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("UserPreferenceList", LOG_FILE());

constexpr std::string_view PREFERENCE_VERSION = "version";
constexpr std::string_view PREFERENCE_LIST = "preferences";

UserPreferenceList::UserPreferenceList() {
}

const std::vector<UserPreferencePtr>& UserPreferenceList::preferences() const {
    return _preferences;
}

size32 UserPreferenceList::size() const {
    return _preferences.size();
}

std::vector<UserPreferencePtr> UserPreferenceList::preference(const std::string& name) const {
    std::vector<UserPreferencePtr> result;
    for (const auto& pref : _preferences) {
        if (pref->name() == name) result.push_back(pref);
    }
    return result;
}

UserPreferencePtr UserPreferenceList::preference(const std::string& category, const std::string& name) const {
    for (const UserPreferencePtr& pref : _preferences) {
        if (pref->category() == category && pref->name() == name) return pref;
    }
    logger->info("Preference category {} and name {} not found", category, name);
    return nullptr;
}

void UserPreferenceList::merge(const UserPreferenceList& global, Merge mode) {
    switch (mode) {
        case Merge::LOCAL_OVERRIDES:
            mergeLocalOverride(global);
            break;
        case Merge::GLOBAL_OVERRIDES:
            mergeGlobalOverride(global);
            break;
    }
}

void UserPreferenceList::mergeLocalOverride(const UserPreferenceList& global) {
    const std::vector<UserPreferencePtr>& globalPrefs = global.preferences();

    // add new prefs from global
    for (const UserPreferencePtr& pref : globalPrefs) {
        UserPreferencePtr myPref = findPreference(pref);
        if (!myPref) {
            addPreference(std::make_shared<UserPreference>(*pref));
        }
    }
}

void UserPreferenceList::mergeGlobalOverride(const UserPreferenceList& global) {
    std::vector<UserPreferencePtr>& myPrefs = _preferences;
    const std::vector<UserPreferencePtr>& globalPrefs = global.preferences();

    // override local
    for (const UserPreferencePtr& pref : myPrefs) {
        UserPreferencePtr otherpref = global.findPreference(pref);
        if (otherpref) {
            pref->setValue(otherpref->value());
            pref->setDomains(otherpref->domains());
            registerDomains(pref);
        }
    }

    // add global ones we do not have
    for (const UserPreferencePtr& globalPref : globalPrefs) {
        UserPreferencePtr myPref = findPreference(globalPref);
        if (!myPref) {
            addPreference(std::make_shared<UserPreference>(*globalPref));
        }
    }
}

// return null if not found
UserPreferencePtr UserPreferenceList::findPreference(const UserPreferencePtr& match) const {
    auto it =
        std::ranges::find_if(_preferences, [&](const UserPreferencePtr& my) { return my->category() == match->category() && my->name() == match->name(); });

    if (it == _preferences.end()) {
        return nullptr;
    }
    return *it;
}

std::set<std::string> UserPreferenceList::categories() const {
    std::set<std::string> categories;

    for (const UserPreferencePtr& pref : _preferences) {
        categories.emplace(pref->category());
    }
    return categories;
}

std::vector<UserPreferencePtr> UserPreferenceList::category(const std::string& category) const {
    std::vector<UserPreferencePtr> prefs;
    for (const UserPreferencePtr& pref : _preferences) {
        if (pref->category() == category) prefs.push_back(pref);
    }
    return prefs;
}

const std::set<std::string>& UserPreferenceList::domains() const {
    return _domains;
}

std::vector<UserPreferencePtr> UserPreferenceList::domain(const std::string& domain) const {
    std::vector<UserPreferencePtr> result;

    for (const UserPreferencePtr& pref : _preferences) {
        if (setContains<std::string>(pref->domains(), domain)) result.push_back(pref);
    }
    return result;
}

// keeps _domains in sync whenever a preference's domain set is introduced or changed;
// called by every path that adds/replaces a preference or mutates its domains in place
void UserPreferenceList::registerDomains(const UserPreferencePtr& pref) {
    for (const auto& domain : pref->domains()) {
        _domains.emplace(domain);
    }
}

void UserPreferenceList::addPreference(UserPreferencePtr pref) {
    registerDomains(pref);
    _preferences.push_back(std::move(pref));
}

void UserPreferenceList::updatePreference(UserPreferencePtr pref) {
    for (auto& existingPref : _preferences) {
        if (existingPref->category() == pref->category() && existingPref->name() == pref->name()) {
            registerDomains(pref);
            existingPref = std::move(pref);
            return;
        }
    }
}

void UserPreferenceList::updatePreference(const std::string& category, const std::string& name, const std::string& value) const {
    for (const auto& existingPref : _preferences) {
        if (existingPref->category() == category && existingPref->name() == name) {
            existingPref->setValue(value);
            return;
        }
    }
}

void UserPreferenceList::load(const std::filesystem::path& conf) {
    _domains.clear();
    _preferences.clear();

    try {
        if (!std::filesystem::exists(conf)) {
            logger->warn("Application preference file [{}] not found. Creating default preferences.", conf.string());
            createDefaultPreferences();
            return;
        }

        std::ifstream f(conf);
        nlohmann::json jsonObj = nlohmann::json::parse(f);

        // TODO handle BAD data
        std::string version = jsonObj[PREFERENCE_VERSION];
        if (_version != std::stoi(version)) {
            logger->warn("Preference version mismatch. Expected [{}] but found [{}]", _version, version);
        }

        nlohmann::json preferenceArray = jsonObj[PREFERENCE_LIST];
        for (const auto& elem : preferenceArray) {
            UserPreferencePtr pref = std::make_shared<UserPreference>();
            nlohmann::ordered_json orderedElem = elem;
            pref->load(orderedElem);
            addPreference(std::move(pref));
        }
    } catch (const std::exception& err) {
        logger->error("Preference [{}] load failed : {}", conf.string(), err.what());
        logger->flush();
        createDefaultPreferences();
    }
}

void UserPreferenceList::save(const std::filesystem::path& conf) const {
    try {
        if (!std::filesystem::exists(conf.parent_path())) {
            logger->warn("Preference directory [{}] not found. Using default location to save preferences", conf.parent_path().string());
            // TODO - try and create directory somehow
        }
        nlohmann::ordered_json preferencesObj;
        preferencesObj[PREFERENCE_VERSION] = std::to_string(_version);

        nlohmann::ordered_json preferenceArray = nlohmann::json::array();

        for (const auto& pref : _preferences) {
            nlohmann::ordered_json singleObj;
            pref->save(singleObj);
            preferenceArray.emplace_back(singleObj);
        }

        preferencesObj[PREFERENCE_LIST] = preferenceArray;
        // to file
        std::ofstream out(conf);
        if (out.is_open()) {
            out << std::setw(4) << preferencesObj;
        } else {
            logger->error("Failed to create preference file for writing: {}", conf.string());
        }
    } catch (const std::exception& err) {
        logger->error("Preference [{}] save failed : {}", conf.string(), err.what());
        logger->flush();
    }
}

void UserPreferenceList::createDefaultPreferences() {
    _domains.clear();
    _preferences.clear();
    std::vector<std::string> dataDomains = {"load", "field"};
    std::vector<std::string> dateDomains = {"date", "format"};

    UserPreferencePtr dateFormat =
        std::make_shared<UserPreference>(PREF_FIELD_DATE_FORMAT, PREF_CAT_DATA_PROCESS, "Date format", "dd-MM-yyyy", dateDomains, UserPreferenceType::String);
    addPreference(std::move(dateFormat));

    UserPreferencePtr delimiter =
        std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "Field Delimiter", ",", dataDomains, UserPreferenceType::String);
    addPreference(std::move(delimiter));

    UserPreferencePtr quotes =
        std::make_shared<UserPreference>(PREF_FIELD_STRIP_QUOTES, PREF_CAT_DATA_PROCESS, "strip quotes", "true", dataDomains, UserPreferenceType::Boolean);
    addPreference(std::move(quotes));
}

}  // namespace dtp
