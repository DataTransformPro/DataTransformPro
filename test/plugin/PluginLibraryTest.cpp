#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>
#include "plugin/PluginLibrary.h"

#include "helper/ApplicationHelper.h"

#include <iostream>

using namespace dtp;
using namespace api;

class QtFixture {
   protected:
    QtFixture() {
        // So plugin path is resolved correctly to application's run directory
        app = createTestApplicationShared();
    }

    ~QtFixture() {
    }

    std::shared_ptr<QApplication> app;
};

TEST_CASE_METHOD(QtFixture, "PluginLibrary constructor initializes empty plugin list", "[PluginLibrary]") {
    PluginLibrary library;
    REQUIRE(library.plugins().empty());
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary pluginPath returns valid path", "[PluginLibrary]") {
    QString path = PluginLibrary::pluginPath();
    REQUIRE(!path.isEmpty());
    REQUIRE(path.contains("plugins"));
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary plugins returns empty vector initially", "[PluginLibrary]") {
    PluginLibrary library;
    const auto& plugins = library.plugins();
    REQUIRE(plugins.size() == 0);
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary load processes plugin directory", "[PluginLibrary]") {
    // we need this for library path resolution
    PluginLibrary library;
    library.load();
    const auto& plugins = library.plugins();
    REQUIRE(plugins.size() > 0);

    for (const auto& entry : plugins) {
        REQUIRE(!entry.name.isEmpty());
        REQUIRE(!entry.description.isEmpty());

        if (auto* ide = std::get_if<KernelDensityPluginInterface*>(&entry.handle)) {
            REQUIRE(LicenseStatus::Valid == (*ide)->licenseStatus());
        }
    }
}

TEST_CASE_METHOD(QtFixture, "PluginLibrary pluginsMatching returns plugins implementing an interface", "[PluginLibrary]") {
    PluginLibrary library;

    SECTION("empty library matches nothing") {
        REQUIRE(library.pluginsMatching<ReportPluginInterface>().empty());
    }

    SECTION("loaded library matches report plugins") {
        library.load();
        const auto reports = library.pluginsMatching<ReportPluginInterface>();
        REQUIRE(!reports.empty());

        for (const auto* report : reports) {
            REQUIRE(report != nullptr);
        }
        // first match agrees with plugin<T>()
        REQUIRE(reports.front() == library.plugin<ReportPluginInterface>());
    }
}
