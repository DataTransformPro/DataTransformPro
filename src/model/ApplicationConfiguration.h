#ifndef DTP_APPLICATIONCONFIGURATION_H
#define DTP_APPLICATIONCONFIGURATION_H
#include <unordered_map>
#include <vector>

#include "UserPreferenceList.h"
#include "Theme.h"

#include <filesystem>

namespace dtp {

std::filesystem::path defaultPath();

class ApplicationConfiguration;

using ApplicationConfigurationPtr = std::shared_ptr<ApplicationConfiguration>;

class ApplicationConfiguration {
    unsigned short _version = 1;
    std::string _workspace;  // id (the .wk file stem)
    std::vector<std::string> _recentWorkspaces;
    UserPreferenceListPtr _globalPreferences;
    std::unordered_map<Id, ThemePtr> _themes;

   public:
    ApplicationConfiguration();

    ~ApplicationConfiguration() = default;

    void save(const std::filesystem::path& conf = defaultPath());

    static ApplicationConfigurationPtr load(const std::filesystem::path& conf = defaultPath());

    void setCurrentWorkspace(const std::string& w);

    const std::string& currentWorkspace() const;

    const UserPreferenceListPtr& globalPreferences() const;

    void addRecentWorkspace(const std::string& name);

    const std::vector<std::string>& workspaces() const;

    bool remapWorkspaces(const std::unordered_map<std::string, std::string>& oldToNew);

    ThemePtr theme(const Id& id) const;

    std::vector<ThemePtr> themes() const;

   private:
    void loadVersion(const nlohmann::json& jsonObj, const std::filesystem::path& conf);

    void loadWorkspace(const nlohmann::json& jsonObj, const std::filesystem::path& conf);

    void loadRecentWorkspaces(const nlohmann::json& jsonObj, const std::filesystem::path& conf);

    static UserPreferenceListPtr loadPreferences(const std::filesystem::path& confDir);

    void savePreferences(const std::filesystem::path& confDir) const;

    static void loadThemes(const ApplicationConfigurationPtr& config, const std::filesystem::path& confDir);

    static void loadSingleTheme(const ApplicationConfigurationPtr& config, const std::filesystem::path& themeFile);

   public:
    ApplicationConfiguration(const ApplicationConfiguration&) = delete;

    ApplicationConfiguration(ApplicationConfiguration&&) = delete;

    ApplicationConfiguration& operator=(const ApplicationConfiguration&) = delete;

    ApplicationConfiguration& operator=(ApplicationConfiguration&&) = delete;
};

}  // namespace dtp

#endif
