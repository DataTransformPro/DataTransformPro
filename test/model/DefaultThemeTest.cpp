#include <catch2/catch_test_macros.hpp>

#include "core/Preference.h"
#include "model/DefaultPreference.h"
#include "model/DefaultTheme.h"

using namespace dtp;

TEST_CASE("defaultTheme - returns a valid non-null theme", "[DefaultTheme]") {
    ThemePtr theme = defaultTheme();

    REQUIRE(theme != nullptr);
    REQUIRE(theme->id() == DEFAULT_THEME_ID);
    REQUIRE(theme->name() == "Light");
    REQUIRE(theme->stylesheet() == ":/image/light.qss");
}

TEST_CASE("defaultTheme - populates colour fields", "[DefaultTheme]") {
    ThemePtr theme = defaultTheme();

    REQUIRE(theme->color(PREF_FIELD_COLOUR_INT) == QColor("#a1a19b"));
    REQUIRE(theme->color(PREF_FIELD_COLOUR_STRING) == QColor("#ab2cab"));
    REQUIRE(theme->color(PREF_FIELD_COLOUR_DATE) == QColor("#a380d1"));
}

TEST_CASE("defaultPreferences - theme preference holds the dark theme id, not its name", "[DefaultTheme]") {
    const UserPreferencePtr theme = defaultPreferences()->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME);

    REQUIRE(theme != nullptr);
    REQUIRE(theme->value() == DARK_THEME_ID);
}
