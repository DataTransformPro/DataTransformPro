
#ifndef DTP_DEFAULTTHEME_H
#define DTP_DEFAULTTHEME_H
#include "model/Theme.h"

#include <filesystem>

namespace dtp {

inline const Id DEFAULT_THEME_ID = "1";
inline const Id DARK_THEME_ID = "2";

ThemePtr defaultTheme();

ThemePtr darkTheme();

// writes light and dark theme files into themesDir
void saveDefaultThemes(const std::filesystem::path& themesDir);

}  // namespace dtp

#endif
