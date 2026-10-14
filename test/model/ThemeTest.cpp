#include <catch2/catch_test_macros.hpp>
#include <QtTest/qtestcase.h>

#include <filesystem>

#include "core/Id.h"
#include "helper/ScopedFileCleanup.h"
#include "model/Theme.h"

using namespace dtp;

TEST_CASE("Theme - default constructed theme is not valid", "[Theme]") {
    Theme theme;

    REQUIRE_FALSE(theme.isValid());
    REQUIRE(theme.id() == NO_ID);
}

TEST_CASE("Theme - setId makes theme valid", "[Theme]") {
    Theme theme;
    theme.setId("theme-1");

    REQUIRE(theme.isValid());
    REQUIRE(theme.id() == "theme-1");
}

TEST_CASE("Theme - name getter and setter", "[Theme]") {
    Theme theme;
    theme.setName("Dark");

    REQUIRE(theme.name() == "Dark");
}

TEST_CASE("Theme - stylesheet getter and setter", "[Theme]") {
    Theme theme;
    theme.setStyleSheet(":/image/dark.qss");

    REQUIRE(theme.stylesheet() == ":/image/dark.qss");
}

TEST_CASE("Theme - chartPen getter and setter", "[Theme]") {
    Theme theme;
    theme.setChartPen(QColor(10, 20, 30));

    REQUIRE(theme.chartPen() == QColor(10, 20, 30));
}

TEST_CASE("Theme - setColor then color returns the stored colour", "[Theme]") {
    Theme theme;
    theme.setColor("integerColour", QColor("#a1a19b"));

    REQUIRE(theme.color("integerColour") == QColor("#a1a19b"));
}

TEST_CASE("Theme - color returns invalid QColor for unknown key", "[Theme]") {
    Theme theme;

    REQUIRE(theme.color("missingKey") == QColor());
}

TEST_CASE("Theme - color with default returns the default for unknown key", "[Theme]") {
    Theme theme;

    REQUIRE(theme.color("missingKey", "#112233") == QColor::fromString("#112233"));
}

TEST_CASE("Theme - color with default returns stored value when key exists", "[Theme]") {
    Theme theme;
    theme.setColor("integerColour", QColor("#a1a19b"));

    REQUIRE(theme.color("integerColour", "#112233") == QColor("#a1a19b"));
}

TEST_CASE("Theme - load returns false for a nonexistent file", "[Theme]") {
    Theme theme;

    REQUIRE_FALSE(theme.load(std::filesystem::path("temp") / "does_not_exist.json"));
}

TEST_CASE("Theme - save then load round trips all fields", "[Theme]") {
    Theme theme;
    theme.setId("theme-2");
    theme.setName("Custom");
    theme.setStyleSheet(":/image/custom.qss");
    theme.setChartPen(QColor(1, 2, 3));
    theme.setColor("integerColour", QColor("#a1a19b"));
    theme.setColor("stringColour", QColor("#ab2cab"));

    const std::filesystem::path path = std::filesystem::path("temp") / "theme.json";
    const ScopedFileCleanup cleanup{path};
    theme.save(path);

    Theme loaded;
    bool ok = loaded.load(path);

    REQUIRE(ok);
    REQUIRE(loaded.id() == "theme-2");
    REQUIRE(loaded.name() == "Custom");
    REQUIRE(loaded.stylesheet() == ":/image/custom.qss");
    REQUIRE(loaded.chartPen() == QColor(1, 2, 3));
    REQUIRE(loaded.color("integerColour") == QColor("#a1a19b"));
    REQUIRE(loaded.color("stringColour") == QColor("#ab2cab"));
}
