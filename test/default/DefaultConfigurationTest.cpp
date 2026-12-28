#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>

#include "default/DefaultConfiguration.h"
#include "io/Directory.h"

using namespace dtp;
namespace fs = std::filesystem;

namespace {

fs::path emptyConfigDir(const std::string& name) {
    const fs::path dir = fs::path("temp") / name;
    fs::remove_all(dir);
    return dir;
}

}  // namespace

TEST_CASE("createDefaultDirectories - creates everything on first run", "[DefaultConfiguration]") {
    const fs::path dir = emptyConfigDir("default_config_first_run");

    createDefaultDirectories(dir);

    REQUIRE(fs::is_directory(dir / DIR_WORKSPACE));
    REQUIRE(fs::is_directory(dir / USER_PLUGINS_DIR));
    REQUIRE_FALSE(fs::is_empty(dir / THEMES_DIR));
    fs::remove_all(dir);
}

TEST_CASE("createDefaultDirectories - restores missing subdirectories", "[DefaultConfiguration]") {
    const fs::path dir = emptyConfigDir("default_config_missing");
    createDefaultDirectories(dir);
    fs::remove_all(dir / DIR_WORKSPACE);
    fs::remove_all(dir / USER_PLUGINS_DIR);
    fs::remove_all(dir / THEMES_DIR);

    createDefaultDirectories(dir);

    REQUIRE(fs::is_directory(dir / DIR_WORKSPACE));
    REQUIRE(fs::is_directory(dir / USER_PLUGINS_DIR));
    REQUIRE_FALSE(fs::is_empty(dir / THEMES_DIR));
    fs::remove_all(dir);
}

TEST_CASE("createDefaultDirectories - leaves existing files alone", "[DefaultConfiguration]") {
    const fs::path dir = emptyConfigDir("default_config_existing");
    fs::create_directories(dir / DIR_WORKSPACE);
    fs::create_directories(dir / THEMES_DIR);
    std::ofstream(dir / DIR_WORKSPACE / "mine.wk") << "abc";

    createDefaultDirectories(dir);

    REQUIRE(fs::file_size(dir / DIR_WORKSPACE / "mine.wk") == 3);
    REQUIRE(fs::is_empty(dir / THEMES_DIR));  // the user removed the theme files - not written again
    fs::remove_all(dir);
}
