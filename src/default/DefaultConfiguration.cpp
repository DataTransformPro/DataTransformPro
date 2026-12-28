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
    // create_directories() returns false, and changes nothing, if the directory already exists
    for (const auto& dir : {configDir / DIR_WORKSPACE, configDir / USER_PLUGINS_DIR}) {
        if (std::filesystem::create_directories(dir)) logger->info("created missing directory {}", dir.string());
    }
    // the built-in light theme is always available, but write both out so users have files to copy/edit
    // only when the directory is new, so edited or deleted theme files are left alone
    const std::filesystem::path themesDir = configDir / THEMES_DIR;
    if (std::filesystem::create_directories(themesDir)) {
        logger->info("created missing directory {}", themesDir.string());
        saveDefaultThemes(themesDir);
    }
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
