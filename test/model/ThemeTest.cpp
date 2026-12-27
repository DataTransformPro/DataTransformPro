#include <catch2/catch_test_macros.hpp>
#include <QtTest/qtestcase.h>

#include <QFile>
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

TEST_CASE("Theme - save then load round trips background", "[Theme]") {
    Theme theme;
    theme.setId("theme-3");
    theme.setName("Background");
    theme.setStyleSheet(":/image/custom.qss");
    theme.setBackground(QColor("#123456"));

    const std::filesystem::path path = std::filesystem::path("temp") / "theme_background.json";
    const ScopedFileCleanup cleanup{path};
    theme.save(path);

    Theme loaded;
    REQUIRE(loaded.load(path));
    REQUIRE(loaded.background() == QColor("#123456"));
}

TEST_CASE("Theme - load without background reads it from stylesheet", "[Theme]") {
    Theme theme;
    theme.setId("theme-4");
    theme.setName("Dark");
    theme.setStyleSheet(REPO_DIR "/image/dark.qss");  // no background set, so none is saved

    const std::filesystem::path path = std::filesystem::path("temp") / "theme_no_background.json";
    const ScopedFileCleanup cleanup{path};
    theme.save(path);

    Theme loaded;
    REQUIRE(loaded.load(path));
    REQUIRE(loaded.background() == QColor("#3c3f41"));
}

TEST_CASE("Theme - load without background or readable qss is invalid", "[Theme]") {
    Theme theme;
    theme.setId("theme-5");
    theme.setName("Missing");
    theme.setStyleSheet(":/image/does_not_exist.qss");

    const std::filesystem::path path = std::filesystem::path("temp") / "theme_missing_qss.json";
    const ScopedFileCleanup cleanup{path};
    theme.save(path);

    Theme loaded;
    REQUIRE(loaded.load(path));
    REQUIRE_FALSE(loaded.background().isValid());
}

TEST_CASE("tableBackground - finds QTableView in a selector list", "[Theme]") {
    REQUIRE(tableBackground("QTreeView, QTableView,\nQTextEdit { background-color: #3c3f41; color: #bbbbbb; }") == QColor("#3c3f41"));
}

TEST_CASE("tableBackground - parses rgb() and background shorthand", "[Theme]") {
    REQUIRE(tableBackground("QTableView { background: rgb(10, 20, 30); }") == QColor(10, 20, 30));
}

TEST_CASE("tableBackground - later rule overrides earlier rule", "[Theme]") {
    REQUIRE(tableBackground("QTableView { background-color: #111111; }\nQTableView { background-color: #222222; }") == QColor("#222222"));
}

TEST_CASE("tableBackground - ignores comments and prefixed properties", "[Theme]") {
    const QString qss =
        "QTableView { background-color: #111111; }\n"
        "QTableView {\n"
        "  /*background: red; /*transparent;*/\n"
        "  alternate-background-color: #414547;\n"
        "  selection-background-color: #4b6eaf;\n"
        "}";
    REQUIRE(tableBackground(qss) == QColor("#111111"));
}

TEST_CASE("tableBackground - ignores gradients and descendant selectors", "[Theme]") {
    const QString qss =
        "QTableView { background-color: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1, stop:0 #54585b, stop:1 #393c3e); }\n"
        "QTableView QTableCornerButton::section { background-color: green; }";
    REQUIRE_FALSE(tableBackground(qss).isValid());
}

TEST_CASE("tableBackground - repo stylesheets", "[Theme]") {
    auto read = [](const char* path) {
        QFile file(path);
        REQUIRE(file.open(QFile::ReadOnly | QFile::Text));
        return QString::fromUtf8(file.readAll());
    };
    REQUIRE(tableBackground(read(REPO_DIR "/image/dark.qss")) == QColor("#3c3f41"));
    REQUIRE_FALSE(tableBackground(read(REPO_DIR "/image/light.qss")).isValid());  // light.qss sets no table background
}
