#include "ApplicationConfiguration.h"

#include "DefaultPreference.h"
#include "DefaultTheme.h"

#include <fstream>
#include <iomanip>
#include <spdlog/sinks/basic_file_sink.h>
#include <nlohmann/json.hpp>
#include "SaveException.h"
#include <filesystem>
#include "core/ContainerHelper.h"
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ApplicationConfiguration", LOG_FILE());

constexpr std::string_view WORKSPACE_CURRENT = "workspace";
constexpr std::string_view WORKSPACES_RECENT = "recentWorkspaces";

namespace fs = std::filesystem;

std::filesystem::path defaultPath() {
    std::filesystem::path conf;
    conf /= homeDirectory();
    conf /= DIR_DTP;
    conf /= APP_CONFIG_FILE;
    return conf;
}

ApplicationConfiguration::ApplicationConfiguration() : _version(DATA_VERSION) {
}

ApplicationConfigurationPtr ApplicationConfiguration::load(const std::filesystem::path& conf) {
    try {
        auto fullPath = std::filesystem::absolute(conf);
        if (!std::filesystem::exists(fullPath)) {
            logger->warn("Application config file [{}] not found. Generating new, default configuration", fullPath.string());

            return generateDefaultConfiguration();
        }

        std::ifstream f(fullPath);
        const nlohmann::json jsonObj = nlohmann::json::parse(f);

        // every key is optional - a missing key falls back to its default, a wrongly typed one
        // throws and drops through to the default configuration below
        const unsigned short version = jsonObj.value(DATA_VERSION_TAG, DATA_VERSION);
        if (version != DATA_VERSION) {
            logger->warn("Application config [{}] version mismatch. Expected [{}] but found [{}]", fullPath.string(), DATA_VERSION, version);
        }

        ApplicationConfigurationPtr config = std::make_shared<ApplicationConfiguration>();
        config->_version = version;
        config->_workspace = jsonObj.value(WORKSPACE_CURRENT, std::string());

        if (const auto it = jsonObj.find(WORKSPACES_RECENT); it != jsonObj.end()) {
            for (const auto& elem : *it) {
                config->_recentWorkspaces.emplace_back(elem.get<std::string>());
            }
        }

        // themes
        auto themePath = conf.parent_path() / THEMES_DIR;
        loadThemes(config, themePath);

        // preferences
        UserPreferenceListPtr prefs = loadPreferences(conf.parent_path());
        config->_globalPreferences = prefs;
        return config;
    } catch (const std::exception& err) {
        logger->error("Application config [{}] load failed : {}. Generating new, default configuration", conf.string(), err.what());
        logger->flush();
        return generateDefaultConfiguration();
    }
}

/**
 * Only called if config file is not found - user deleted or some other issue
 * @return viable default configuration
 */
ApplicationConfigurationPtr ApplicationConfiguration::generateDefaultConfiguration() {
    ApplicationConfigurationPtr config = std::make_shared<ApplicationConfiguration>();
    config->_version = DATA_VERSION;
    ThemePtr theme = defaultTheme();
    config->_themes.emplace(theme->id(), theme);
    config->_workspace = "";

    config->_globalPreferences = defaultPreferences();
    return config;
}

void ApplicationConfiguration::loadThemes(const ApplicationConfigurationPtr& config, const std::filesystem::path& themeDir) {
    if (!std::filesystem::exists(themeDir)) {
        logger->warn("Theme directory [{}] not found. Using default location to load themes.", themeDir.string());
        ThemePtr theme = defaultTheme();
        config->_themes.emplace(theme->id(), std::move(theme));
        return;
    }
    for (const auto& entry : fs::directory_iterator(themeDir)) {
        // Ensure it's a regular file and matches the targeted extension
        if (entry.is_regular_file() && entry.path().extension() == THEME_FILE_EXT) {
            loadSingleTheme(config, entry.path());
        }
    }
}

void ApplicationConfiguration::loadSingleTheme(const ApplicationConfigurationPtr& config, const std::filesystem::path& themeFile) {
    logger->debug("Loading theme from {}", themeFile.string());
    ThemePtr theme = std::make_shared<Theme>();

    bool success = theme->load(themeFile);
    if (success && theme->isValid()) {
        logger->info("Theme [{}] [{}] loaded from {}", theme->id(), theme->name(), themeFile.string());
        config->_themes.emplace(theme->id(), std::move(theme));
    }
}

UserPreferenceListPtr ApplicationConfiguration::loadPreferences(const std::filesystem::path& confDir) {
    std::filesystem::path fullPath(confDir);
    std::filesystem::path prefPath(fullPath);
    prefPath /= PREFERENCE_FILE;
    logger->debug("Loading preferences from [{}]", prefPath.string());
    UserPreferenceListPtr prefs = std::make_unique<UserPreferenceList>();
    prefs->load(prefPath);
    logger->info("Loaded preferences from [{}]", fullPath.string());
    return prefs;
}

void ApplicationConfiguration::save(const std::filesystem::path& conf) {
    try {
        savePreferences(conf.parent_path());

        if (!std::filesystem::exists(conf)) {
            logger->warn("Application config file [{}] not found. Using default location to save application configuration", conf.string());
        }
        nlohmann::ordered_json jsonObj;
        jsonObj[DATA_VERSION_TAG] = _version;
        jsonObj[WORKSPACE_CURRENT] = _workspace;
        nlohmann::ordered_json recentWorkspacesArray = nlohmann::json::array();
        for (const auto& name : _recentWorkspaces) {
            recentWorkspacesArray.emplace_back(name);
        }
        jsonObj[WORKSPACES_RECENT] = recentWorkspacesArray;

        // to file
        std::ofstream out(conf);
        if (out.is_open()) {
            out << std::setw(4) << jsonObj;
        } else {
            throw std::runtime_error("Failed to create application configuration file for writing.");
        }
    } catch (const std::exception& err) {
        throw SaveException("Application config [" + conf.string() + "] save failed unexpectedly: " + err.what());
    }
}

void ApplicationConfiguration::savePreferences(const std::filesystem::path& confDir) const {
    std::filesystem::path fullPath(confDir);
    fullPath /= PREFERENCE_FILE;
    _globalPreferences->save(fullPath);
}

void ApplicationConfiguration::setCurrentWorkspace(const std::string& w) {
    if (_workspace != w) addRecentWorkspace(_workspace);
    _workspace = w;
}

void ApplicationConfiguration::addRecentWorkspace(const std::string& name) {
    if (name.empty()) return;
    dtp::addUnique<std::string>(_recentWorkspaces, name);
}

const std::vector<std::string>& ApplicationConfiguration::workspaces() const {
    return _recentWorkspaces;
}

ThemePtr ApplicationConfiguration::theme(const Id& id) const {
    auto it = _themes.find(id);
    if (it == _themes.end()) {
        logger->warn("Theme [{}] not found. Using default theme instead.", id);
        return defaultTheme();
    }
    return it->second;
}

std::vector<ThemePtr> ApplicationConfiguration::themes() const {
    std::vector<ThemePtr> result;
    result.reserve(_themes.size());
    for (const auto& val : _themes | std::views::values) {
        result.push_back(val);
    }
    return result;
}

const std::string& ApplicationConfiguration::currentWorkspace() const {
    return _workspace;
}

const UserPreferenceListPtr& ApplicationConfiguration::globalPreferences() const {
    return _globalPreferences;
}

}  // namespace dtp
