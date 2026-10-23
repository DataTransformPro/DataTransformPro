#include "DefaultTheme.h"

#include "io/Directory.h"

namespace dtp {

// light - created if no themes found on file - which is an error
ThemePtr defaultTheme() {
    ThemePtr theme = std::make_shared<Theme>();
    theme->setId(DEFAULT_THEME_ID);
    theme->setName("Light");
    theme->setStyleSheet(":/image/light.qss");
    theme->setChartPen(QColor(50, 50, 50));

    return theme;
}

// dark - written to the themes directory on first run
ThemePtr darkTheme() {
    ThemePtr theme = std::make_shared<Theme>();
    theme->setId(DARK_THEME_ID);
    theme->setName("Dark");
    theme->setStyleSheet(":/image/dark.qss");
    theme->setChartPen(QColor(200, 200, 200));

    return theme;
}

std::vector<std::pair<std::string, ThemePtr>> builtInThemes() {
    return {{"light", defaultTheme()}, {"dark", darkTheme()}};
}

void saveDefaultThemes(const std::filesystem::path& themesDir) {
    for (const auto& [stem, theme] : builtInThemes()) {
        std::filesystem::path path(themesDir / stem);
        path += THEME_FILE_EXT;
        theme->save(path);
    }
}

}  // namespace dtp
