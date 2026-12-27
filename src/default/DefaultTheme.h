
#ifndef DTP_DEFAULTTHEME_H
#define DTP_DEFAULTTHEME_H
#include "model/Theme.h"

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace dtp {

inline const Id DEFAULT_THEME_ID = "1";
inline const Id DARK_THEME_ID = "2";

ThemePtr defaultTheme();

ThemePtr darkTheme();

// built-in themes, each with the file stem it is saved under in the themes directory
std::vector<std::pair<std::string, ThemePtr>> builtInThemes();

// writes the built-in theme files into themesDir
void saveDefaultThemes(const std::filesystem::path& themesDir);

}  // namespace dtp

#endif
