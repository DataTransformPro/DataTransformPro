#include <iostream>
#include <qtextstream.h>

#include "core/Preference.h"
#include "model/UserPreference.h"
#include "model/UserPreferenceList.h"
#include "core/DateParser.h"
#include "io/Directory.h"
#include "model/DefaultPreference.h"
#include "model/DefaultTheme.h"
#include "model/Theme.h"

using namespace dtp;

void generatePreferences() {
    UserPreferenceListPtr list = defaultPreferences();

    nlohmann::ordered_json obj;

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / ".DataTransformPro" / "preference.json";
    list->save(path);
    std::cout << path.string() << std::endl;

    std::filesystem::path path2(homeDirectory());
    path2 /= ".DataTransformPro";
    path2 /= "preference.json";
    list->save(path2);
    std::cout << path2.string() << std::endl;
}

void generateThemes() {
    // LIGHT THEME
    ThemePtr lightTheme = std::make_shared<Theme>();
    lightTheme->setId(DEFAULT_THEME_ID);
    lightTheme->setName("Light");
    lightTheme->setStyleSheet(":/image/light.qss");

    lightTheme->setChartPen(QColor(50, 50, 50));

    lightTheme->setColour(PREF_FIELD_COLOUR_INT, QColor("#a1a19b"));
    lightTheme->setColour(PREF_FIELD_COLOUR_REAL, QColor("#a1a19b"));
    lightTheme->setColour(PREF_FIELD_COLOUR_STRING, QColor("#ab2cab"));
    lightTheme->setColour(PREF_FIELD_COLOUR_BOOL, QColor("#a1a19b"));
    lightTheme->setColour(PREF_FIELD_COLOUR_CATEGORY, QColor("#a1a19b"));
    lightTheme->setColour(PREF_FIELD_COLOUR_DATE, QColor("#a380d1"));
    lightTheme->setColour(PREF_FIELD_COLOUR_ROWNUM, QColor("#89ab8e"));

    std::string file = "light" + std::string(THEME_FILE_EXT);
    std::filesystem::path lightPath(homeDirectory());
    lightPath /= ".DataTransformPro";
    lightPath /= THEMES_DIR;
    lightPath /= file;
    lightTheme->save(lightPath);
    std::cout << lightPath.string() << std::endl;

    std::filesystem::path lightPathRepo = std::filesystem::path(REPO_DIR) / ".DataTransformPro" / THEMES_DIR/ file;
    lightTheme->save(lightPathRepo);
    std::cout << lightPathRepo.string() << std::endl;

    // DARK THEME
    ThemePtr darkTheme = std::make_shared<Theme>();
    darkTheme->setId(DARK_THEME_ID);
    darkTheme->setName("Dark");
    darkTheme->setStyleSheet(":/image/dark.qss");

    darkTheme->setChartPen(QColor(200, 200, 200));

    darkTheme->setColour(PREF_FIELD_COLOUR_INT, QColor("#a1a19b"));
    darkTheme->setColour(PREF_FIELD_COLOUR_REAL, QColor("#a1a19b"));
    darkTheme->setColour(PREF_FIELD_COLOUR_STRING, QColor("#ab2cab"));
    darkTheme->setColour(PREF_FIELD_COLOUR_BOOL, QColor("#a1a19b"));
    darkTheme->setColour(PREF_FIELD_COLOUR_CATEGORY, QColor("#a1a19b"));
    darkTheme->setColour(PREF_FIELD_COLOUR_DATE, QColor("#a380d1"));
    darkTheme->setColour(PREF_FIELD_COLOUR_ROWNUM, QColor("#89ab8e"));

    file = "dark" + std::string(THEME_FILE_EXT);
    std::filesystem::path darkPath(homeDirectory());
    darkPath /= ".DataTransformPro";
    darkPath /= THEMES_DIR;
    darkPath /= file;
    darkTheme->save(darkPath);
    std::cout << darkPath.string() << std::endl;

    std::filesystem::path darkPathRepo = std::filesystem::path(REPO_DIR) / ".DataTransformPro" / THEMES_DIR/ file;
    darkTheme->save(darkPathRepo);
    std::cout << darkPathRepo.string() << std::endl;
}

int main() {
    generatePreferences();

    generateThemes();
}
