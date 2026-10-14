#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>

#include "model/ApplicationConfiguration.h"
#include "helper/ScopedFileCleanup.h"
#include "io/Directory.h"
#include "model/DefaultTheme.h"

using namespace dtp;

TEST_CASE("defaultPath", "[ApplicationConfiguration]") {
    const std::filesystem::path expected = std::filesystem::path(homeDirectory()) / ".DataTransformPro" / "application.conf";

    REQUIRE(expected == defaultPath());
}

TEST_CASE("basic application config", "[ApplicationConfiguration]") {
    ApplicationConfiguration conf;
    conf.setCurrentWorkspace("w100");
    conf.addRecentWorkspace("old1");
    conf.addRecentWorkspace("old1");  // ensure dupes not added
    conf.addRecentWorkspace("old2");

    REQUIRE(2 == conf.workspaces().size());
    REQUIRE("w100" == conf.currentWorkspace());
}

TEST_CASE("default-constructed config has default preferences but no theme yet", "[ApplicationConfiguration]") {
    ApplicationConfiguration conf;

    REQUIRE(conf.globalPreferences() != nullptr);
    REQUIRE(conf.themes().empty());
}

TEST_CASE("theme falls back to default theme for unknown id", "[ApplicationConfiguration]") {
    ApplicationConfiguration conf;

    ThemePtr t = conf.theme("no-such-theme-id");

    REQUIRE(t != nullptr);
    REQUIRE(t->id() == DEFAULT_THEME_ID);
}

TEST_CASE("load generates default configuration when file missing", "[ApplicationConfiguration]") {
    std::filesystem::path missing = std::filesystem::path("temp") / "does_not_exist.conf";
    std::filesystem::remove(missing);

    ApplicationConfigurationPtr conf = ApplicationConfiguration::load(missing);

    REQUIRE(conf != nullptr);
    REQUIRE(conf->currentWorkspace().empty());
    REQUIRE(conf->workspaces().empty());
    REQUIRE(conf->globalPreferences() != nullptr);

    std::vector<ThemePtr> themes = conf->themes();
    REQUIRE(themes.size() == 1);
    REQUIRE(themes[0]->id() == DEFAULT_THEME_ID);
    REQUIRE(conf->theme(DEFAULT_THEME_ID)->id() == DEFAULT_THEME_ID);
}

TEST_CASE("save and load round trip persists workspace and recent workspaces", "[ApplicationConfiguration]") {
    const std::filesystem::path confPath = std::filesystem::path("temp") / "app_config_roundtrip.conf";
    const std::filesystem::path prefPath = std::filesystem::path("temp") / PREFERENCE_FILE;
    std::filesystem::remove(confPath);
    std::filesystem::remove(prefPath);
    // removed again on exit, even when a REQUIRE below fails
    const ScopedFileCleanup confCleanup{confPath};
    const ScopedFileCleanup prefCleanup{prefPath};

    // start from a generated default configuration so globalPreferences() is populated -
    // save() dereferences it via savePreferences()
    ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);
    conf->setCurrentWorkspace("workspaceA");
    conf->addRecentWorkspace("old1");
    conf->addRecentWorkspace("old2");

    conf->save(confPath);

    ApplicationConfigurationPtr reloaded = ApplicationConfiguration::load(confPath);

    REQUIRE(reloaded->currentWorkspace() == "workspaceA");
    REQUIRE(reloaded->workspaces() == conf->workspaces());
    REQUIRE(reloaded->globalPreferences() != nullptr);
}

TEST_CASE("load falls back to defaults for missing keys", "[ApplicationConfiguration]") {
    const std::filesystem::path confPath = std::filesystem::path("temp") / "app_config_missing_keys.conf";
    const ScopedFileCleanup confCleanup{confPath};
    std::ofstream(confPath) << R"({"workspace": "w1"})";

    ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);

    REQUIRE(conf != nullptr);
    REQUIRE(conf->currentWorkspace() == "w1");
    REQUIRE(conf->workspaces().empty());
    REQUIRE(conf->globalPreferences() != nullptr);
}

TEST_CASE("load returns default configuration for malformed file", "[ApplicationConfiguration]") {
    const std::filesystem::path confPath = std::filesystem::path("temp") / "app_config_malformed.conf";
    const ScopedFileCleanup confCleanup{confPath};

    SECTION("not json") {
        std::ofstream(confPath) << "{ not json";
    }
    SECTION("wrongly typed key") {
        std::ofstream(confPath) << R"({"version": 1, "workspace": 42, "recentWorkspaces": []})";
    }

    ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);

    REQUIRE(conf != nullptr);
    REQUIRE(conf->currentWorkspace().empty());
    REQUIRE(conf->globalPreferences() != nullptr);
    REQUIRE(conf->theme(DEFAULT_THEME_ID)->id() == DEFAULT_THEME_ID);
}

TEST_CASE("load keeps valid sections when another section is malformed", "[ApplicationConfiguration]") {
    const std::filesystem::path confPath = std::filesystem::path("temp") / "app_config_partial.conf";
    const ScopedFileCleanup confCleanup{confPath};

    SECTION("wrongly typed workspace keeps recent workspaces") {
        std::ofstream(confPath) << R"({"version": 1, "workspace": 42, "recentWorkspaces": ["old1", "old2"]})";

        ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);

        REQUIRE(conf->currentWorkspace().empty());
        REQUIRE(conf->workspaces() == std::vector<std::string>{"old1", "old2"});
        REQUIRE(conf->globalPreferences() != nullptr);
    }
    SECTION("bad recent workspace entry is skipped, others kept") {
        std::ofstream(confPath) << R"({"version": 1, "workspace": "w1", "recentWorkspaces": ["old1", 7, "old2"]})";

        ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);

        REQUIRE(conf->currentWorkspace() == "w1");
        REQUIRE(conf->workspaces() == std::vector<std::string>{"old1", "old2"});
    }
    SECTION("recent workspaces not an array keeps workspace") {
        std::ofstream(confPath) << R"({"version": "x", "workspace": "w1", "recentWorkspaces": "old1"})";

        ApplicationConfigurationPtr conf = ApplicationConfiguration::load(confPath);

        REQUIRE(conf->currentWorkspace() == "w1");
        REQUIRE(conf->workspaces().empty());
    }
}

TEST_CASE("remapWorkspaces replaces current and recent workspaces and drops duplicates", "[ApplicationConfiguration]") {
    ApplicationConfiguration conf;
    conf.addRecentWorkspace("first");
    conf.addRecentWorkspace("w2");
    conf.addRecentWorkspace("second");
    conf.setCurrentWorkspace("current");

    const std::unordered_map<std::string, std::string> oldToNew{{"first", "w1"}, {"second", "w2"}, {"current", "w3"}};
    REQUIRE(conf.remapWorkspaces(oldToNew));
    REQUIRE(conf.currentWorkspace() == "w3");
    REQUIRE(conf.workspaces() == std::vector<std::string>{"w1", "w2"});

    // already migrated: nothing left to change
    REQUIRE_FALSE(conf.remapWorkspaces(oldToNew));
}
