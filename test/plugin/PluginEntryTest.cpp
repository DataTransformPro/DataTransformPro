#include <catch2/catch_test_macros.hpp>

#include "plugin/PluginEntry.h"

using namespace dtp;
using namespace api;

static PluginEntry makeEntry() {
    PluginEntry entry;
    entry.iid = "com.dtp.Widget";
    entry.implementedInterfaces = QStringList{"com.dtp.Widget", "com.dtp.Plugin"};
    entry.name = "My Plugin";
    entry.description = "Does things";
    entry.version = PluginVersion(1, 2, 3);
    return entry;
}

TEST_CASE("PluginEntry equality - identical entries are equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();

    REQUIRE(a == b);
}

TEST_CASE("PluginEntry equality - differing iid are not equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    b.iid = "com.dtp.Other";

    REQUIRE_FALSE(a == b);
}

TEST_CASE("PluginEntry equality - differing name are not equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    b.name = "Other Plugin";

    REQUIRE_FALSE(a == b);
}

TEST_CASE("PluginEntry equality - differing description are not equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    b.description = "Other description";

    REQUIRE_FALSE(a == b);
}

TEST_CASE("PluginEntry equality - differing implementedInterfaces are not equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    b.implementedInterfaces = QStringList{"com.dtp.Widget"};

    REQUIRE_FALSE(a == b);
}

TEST_CASE("PluginEntry equality - differing version are not equal", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    b.version = PluginVersion(9, 9, 9);

    REQUIRE_FALSE(a == b);
}

TEST_CASE("PluginEntry equality - handle is excluded from comparison", "[PluginEntry]") {
    PluginEntry a = makeEntry();
    PluginEntry b = makeEntry();
    a.handle = static_cast<PluginInterface*>(nullptr);
    b.handle = static_cast<WidgetPluginInterface*>(nullptr);

    REQUIRE(a == b);
}
