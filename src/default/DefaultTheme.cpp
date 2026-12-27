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
    // light.qss sets no QTableView background, so the table shows the Qt default (white)
    if (!theme->loadBackgroundFromStyleSheet()) theme->setBackground(QColor("#ffffff"));

    return theme;
}

// dark - written to the themes directory on first run
ThemePtr darkTheme() {
    ThemePtr theme = std::make_shared<Theme>();
    theme->setId(DARK_THEME_ID);
    theme->setName("Dark");
    theme->setStyleSheet(":/image/dark.qss");
    theme->setChartPen(QColor(200, 200, 200));
    // fallback is the dark.qss QTableView background, for when the resource isn't linked in (e.g. tools)
    if (!theme->loadBackgroundFromStyleSheet()) theme->setBackground(QColor("#3c3f41"));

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
