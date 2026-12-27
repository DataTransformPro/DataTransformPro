#include "ApplicationConfiguration.h"

#include "default/DefaultPreference.h"
#include "default/DefaultTheme.h"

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

ApplicationConfiguration::ApplicationConfiguration() : _version(DATA_VERSION), _globalPreferences(defaultPreferences()) {
}

/**
 * @return parsed config file, or an empty object if the file is missing or unparseable
 */
static nlohmann::json parseConfigFile(const std::filesystem::path& conf) {
    try {
        const auto fullPath = std::filesystem::absolute(conf);
        if (!std::filesystem::exists(fullPath)) {
            logger->warn("Application config file [{}] not found. Using default workspace settings", fullPath.string());
            return nlohmann::json::object();
        }
        std::ifstream f(fullPath);
        nlohmann::json jsonObj = nlohmann::json::parse(f);
        if (!jsonObj.is_object()) {
            logger->error("Application config [{}] is not a json object. Using default workspace settings", fullPath.string());
            return nlohmann::json::object();
        }
        return jsonObj;
    } catch (const std::exception& err) {
        logger->error("Application config [{}] parse failed : {}. Using default workspace settings", conf.string(), err.what());
        logger->flush();
        return nlohmann::json::object();
    }
}

ApplicationConfigurationPtr ApplicationConfiguration::load(const std::filesystem::path& conf) {
    // each section loads independently and falls back to its own default on failure - one bad
    // section must not discard the others, as the next save() would overwrite them with defaults
    ApplicationConfigurationPtr config = std::make_shared<ApplicationConfiguration>();
    config->_version = DATA_VERSION;

    // every key is optional - a missing key falls back to its default
    const nlohmann::json jsonObj = parseConfigFile(conf);

    config->loadVersion(jsonObj, conf);
    config->loadWorkspace(jsonObj, conf);
    config->loadRecentWorkspaces(jsonObj, conf);
    loadThemes(config, conf.parent_path() / THEMES_DIR);
    config->_globalPreferences = loadPreferences(conf.parent_path());
    return config;
}

void ApplicationConfiguration::loadVersion(const nlohmann::json& jsonObj, const std::filesystem::path& conf) {
    try {
        const unsigned short version = jsonObj.value(DATA_VERSION_TAG, DATA_VERSION);
        if (version != DATA_VERSION) {
            logger->warn("Application config [{}] version mismatch. Expected [{}] but found [{}]", conf.string(), DATA_VERSION, version);
        }
        _version = version;
    } catch (const std::exception& err) {
        logger->warn("Application config [{}] has invalid [{}] : {}", conf.string(), DATA_VERSION_TAG, err.what());
    }
}

void ApplicationConfiguration::loadWorkspace(const nlohmann::json& jsonObj, const std::filesystem::path& conf) {
    try {
        _workspace = jsonObj.value(WORKSPACE_CURRENT, std::string());
    } catch (const std::exception& err) {
        logger->warn("Application config [{}] has invalid [{}] : {}", conf.string(), WORKSPACE_CURRENT, err.what());
    }
}

void ApplicationConfiguration::loadRecentWorkspaces(const nlohmann::json& jsonObj, const std::filesystem::path& conf) {
    const auto it = jsonObj.find(WORKSPACES_RECENT);
    if (it == jsonObj.end()) return;
    if (!it->is_array()) {
        logger->warn("Application config [{}] has invalid [{}] : not an array", conf.string(), WORKSPACES_RECENT);
        return;
    }
    for (const auto& elem : *it) {
        // skip just the bad entry, keep the rest
        if (!elem.is_string()) {
            logger->warn("Skipping invalid entry in [{}] : {}", WORKSPACES_RECENT, elem.dump());
            continue;
        }
        _recentWorkspaces.emplace_back(elem.get<std::string>());
    }
}

void ApplicationConfiguration::loadThemes(const ApplicationConfigurationPtr& config, const std::filesystem::path& themeDir) {
    // built-in themes are always available, even if the directory is missing, empty or unreadable
    const auto builtIns = builtInThemes();
    for (const auto& theme : builtIns | std::views::values) config->_themes.try_emplace(theme->id(), theme);
    try {
        if (!std::filesystem::exists(themeDir)) {
            logger->warn("Theme directory [{}] not found. Using built-in default theme only.", themeDir.string());
        } else {
            for (const auto& entry : fs::directory_iterator(themeDir)) {
                // Ensure it's a regular file and matches the targeted extension
                if (entry.is_regular_file() && entry.path().extension() == THEME_FILE_EXT) {
                    loadSingleTheme(config, entry.path());
                }
            }
        }
    } catch (const std::exception& err) {
        logger->error("Theme load from [{}] failed : {}", themeDir.string(), err.what());
    }

    // no theme file replaced a built-in theme - recreate its file. Theme::save() logs rather than throws
    for (const auto& [stem, theme] : builtIns) {
        if (config->_themes.at(theme->id()) != theme) continue;
        std::filesystem::path path(themeDir / stem);
        path += THEME_FILE_EXT;
        logger->warn("Theme file [{}] not loaded. Creating it from the built-in theme", path.string());
        theme->save(path);
    }
}

void ApplicationConfiguration::loadSingleTheme(const ApplicationConfigurationPtr& config, const std::filesystem::path& themeFile) {
    logger->debug("Loading theme from {}", themeFile.string());
    ThemePtr theme = std::make_shared<Theme>();

    bool success = theme->load(themeFile);
    if (success && theme->isValid()) {
        logger->info("Theme [{}] [{}] loaded from {}", theme->id(), theme->name(), themeFile.string());
        // a theme file overrides the built-in theme with the same id
        config->_themes.insert_or_assign(theme->id(), std::move(theme));
    }
}

UserPreferenceListPtr ApplicationConfiguration::loadPreferences(const std::filesystem::path& confDir) {
    std::filesystem::path fullPath(confDir);
    std::filesystem::path prefPath(fullPath);
    prefPath /= PREFERENCE_FILE;
    logger->debug("Loading preferences from [{}]", prefPath.string());
    try {
        UserPreferenceListPtr prefs = std::make_shared<UserPreferenceList>();
        prefs->load(prefPath);
        // a file saved by an older version lacks newer preferences - add their defaults, keep saved values
        prefs->merge(*defaultPreferences(), Merge::LOCAL_OVERRIDES);
        logger->info("Loaded preferences from [{}]", fullPath.string());
        return prefs;
    } catch (const std::exception& err) {
        logger->error("Preference load from [{}] failed : {}. Using default preferences", prefPath.string(), err.what());
        return defaultPreferences();
    }
}

void ApplicationConfiguration::save(const std::filesystem::path& conf) {
    try {
        if (!std::filesystem::exists(conf)) {
            logger->warn("Application config file [{}] not found. It will be created", conf.string());
        }
        nlohmann::ordered_json jsonObj;
        jsonObj[DATA_VERSION_TAG] = _version;
        jsonObj[WORKSPACE_CURRENT] = _workspace;
        nlohmann::ordered_json recentWorkspacesArray = nlohmann::json::array();
        for (const auto& name : _recentWorkspaces) {
            recentWorkspacesArray.emplace_back(name);
        }
        jsonObj[WORKSPACES_RECENT] = recentWorkspacesArray;

        // write to a temp file first so a failed/partial write never truncates an existing config file
        std::filesystem::path tempPath = conf;
        tempPath += ".tmp";
        {
            std::ofstream out(tempPath);
            if (!out.is_open()) {
                throw std::runtime_error("Failed to create application configuration file for writing.");
            }
            out << std::setw(4) << jsonObj;
            out.close();
            if (out.fail()) {
                std::error_code ignored;
                std::filesystem::remove(tempPath, ignored);
                throw std::runtime_error("Failed to write application configuration file.");
            }
        }

        std::error_code ec;
        std::filesystem::rename(tempPath, conf, ec);  // replaces an existing file
        if (ec) {
            std::filesystem::remove(tempPath, ec);
            throw std::runtime_error("Failed to replace application configuration file.");
        }

        // after the config file, so a preference save failure doesn't also lose the config
        savePreferences(conf.parent_path());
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

/**
 * Replaces current/recent workspace references found in `oldToNew` (e.g. names -> ids after
 * Workspace::migrateWorkspaceFiles()). Duplicates created by the remap are dropped.
 * @return true if anything changed, so the caller knows to save
 */
bool ApplicationConfiguration::remapWorkspaces(const std::unordered_map<std::string, std::string>& oldToNew) {
    bool changed = false;
    if (const auto it = oldToNew.find(_workspace); it != oldToNew.end() && it->second != _workspace) {
        _workspace = it->second;
        changed = true;
    }

    std::vector<std::string> recent;
    recent.reserve(_recentWorkspaces.size());
    for (const std::string& w : _recentWorkspaces) {
        const auto it = oldToNew.find(w);
        const std::string& mapped = it != oldToNew.end() ? it->second : w;
        if (mapped != w) changed = true;
        dtp::addUnique<std::string>(recent, mapped);
    }
    if (recent.size() != _recentWorkspaces.size()) changed = true;
    _recentWorkspaces = std::move(recent);
    return changed;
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
