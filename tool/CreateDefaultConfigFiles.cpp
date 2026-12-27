#include <iostream>
#include <qtextstream.h>

#include "core/Preference.h"
#include "model/UserPreference.h"
#include "model/UserPreferenceList.h"
#include "core/DateParser.h"
#include "io/Directory.h"
#include "default/DefaultPreference.h"
#include "default/DefaultTheme.h"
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
    const std::filesystem::path homeThemes = std::filesystem::path(homeDirectory()) / ".DataTransformPro" / THEMES_DIR;
    saveDefaultThemes(homeThemes);
    std::cout << homeThemes.string() << std::endl;

    const std::filesystem::path repoThemes = std::filesystem::path(REPO_DIR) / ".DataTransformPro" / THEMES_DIR;
    saveDefaultThemes(repoThemes);
    std::cout << repoThemes.string() << std::endl;
}

int main() {
    generatePreferences();

    generateThemes();
}
