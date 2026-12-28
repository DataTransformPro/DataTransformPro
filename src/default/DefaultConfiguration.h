#ifndef DTP_DEFAULTCONFIGURATION_H
#define DTP_DEFAULTCONFIGURATION_H
#include <filesystem>
#include <string_view>

namespace dtp {

constexpr std::string_view DEFAULT_WORKSPACE_NAME = "My Workspace";

// creates configDir and its workspace, plugins and themes directories where missing; the default theme files
// are written only when the themes directory is new. Safe to call on every start. Throws
// std::filesystem::filesystem_error if a directory cannot be created
void createDefaultDirectories(const std::filesystem::path& configDir);

// creates an empty default workspace, plus an application configuration at conf that points to it
// and uses default preferences (light theme). Throws if either cannot be saved
void createDefaultConfiguration(const std::filesystem::path& conf);

}  // namespace dtp

#endif
