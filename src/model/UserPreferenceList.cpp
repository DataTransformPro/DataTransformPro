#include "UserPreferenceList.h"

#include "ApplicationConfiguration.h"
#include "DefaultPreference.h"
#include "SaveException.h"

#include <spdlog/sinks/basic_file_sink.h>
#include "core/ContainerHelper.h"
#include "io/Directory.h"
#include <fstream>
#include <algorithm>
#include <charconv>
#include <iomanip>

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

// a missing or malformed version is only a warning: throwing here would replace the user's preferences with defaults
void UserPreferenceList::checkVersion(const nlohmann::ordered_json& jsonObj) const {
    const auto it = jsonObj.find(PREFERENCE_VERSION);
    if (it == jsonObj.end()) {
        logger->warn("Preference version not found. Expected [{}]", _version);
        return;
    }

    int version = 0;
    bool parsed = false;
    if (it->is_number_integer()) {
        version = it->get<int>();
        parsed = true;
    } else if (it->is_string()) {
        const std::string& text = it->get_ref<const std::string&>();
        const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), version);
        parsed = ec == std::errc() && ptr == text.data() + text.size();
    }

    if (!parsed) {
        logger->warn("Preference version [{}] is not a valid integer. Expected [{}]", it->dump(), _version);
        return;
    }
    if (version != _version) {
        logger->warn("Preference version mismatch. Expected [{}] but found [{}]", _version, version);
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
        nlohmann::ordered_json jsonObj = nlohmann::ordered_json::parse(f);

        checkVersion(jsonObj);

        const nlohmann::ordered_json& preferenceArray = jsonObj.at(PREFERENCE_LIST);
        for (const auto& elem : preferenceArray) {
            // one bad entry must not discard the rest: the next save() would overwrite the user's file with defaults
            try {
                UserPreferencePtr pref = std::make_shared<UserPreference>();
                pref->load(elem);
                addPreference(std::move(pref));
            } catch (const std::exception& err) {
                logger->warn("Skipping invalid preference in [{}] : {}", conf.string(), err.what());
            }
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
            throw std::runtime_error("Preference directory [" + conf.parent_path().string() + "] not found");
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
        if (!out.is_open()) {
            throw std::runtime_error("Failed to create preference file for writing");
        }
        out << std::setw(4) << preferencesObj;
        out.flush();
        if (!out) {
            throw std::runtime_error("Failed to write preference file");
        }
    } catch (const std::exception& err) {
        logger->error("Preference [{}] save failed : {}", conf.string(), err.what());
        logger->flush();
        throw SaveException("Preference [" + conf.string() + "] save failed : " + err.what());
    }
}

void UserPreferenceList::createDefaultPreferences() {
    _domains.clear();
    _preferences.clear();
    // single source of defaults - see DefaultPreference.cpp
    const UserPreferenceListPtr defaults = defaultPreferences();
    for (const auto& pref : defaults->preferences()) {
        addPreference(pref);
    }
}

}  // namespace dtp
