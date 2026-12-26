#include "DefaultConfiguration.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "DefaultTheme.h"
#include "core/Preference.h"
#include "io/Directory.h"
#include "model/ApplicationConfiguration.h"
#include "model/Workspace.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DefaultConfiguration", LOG_FILE());

void createDefaultDirectories(const std::filesystem::path& configDir) {
    logger->info("configuration directory {} not found. Creating it", configDir.string());
    std::filesystem::create_directories(configDir / DIR_WORKSPACE);
    std::filesystem::create_directories(configDir / USER_PLUGINS_DIR);
    // the built-in light theme is always available, but write both out so users have files to copy/edit
    saveDefaultThemes(configDir / THEMES_DIR);
}

void createDefaultConfiguration(const std::filesystem::path& conf) {
    logger->info("application configuration {} not found. Creating default configuration", conf.string());
    Workspace workspace{std::string(DEFAULT_WORKSPACE_NAME)};
    std::filesystem::path workspacePath(conf.parent_path() / DIR_WORKSPACE / workspace.id());
    workspacePath += Workspace::FILE_EXTENSION;
    workspace.save(workspacePath);

    ApplicationConfiguration config;  // default preferences
    config.setCurrentWorkspace(workspace.id());
    // new installs start with the light theme (the default preference is dark)
    const UserPreferencePtr theme = config.globalPreferences()->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME);
    if (theme != nullptr) theme->setValue(DEFAULT_THEME_ID);
    config.save(conf);  // also writes preference.json
}

}  // namespace dtp
