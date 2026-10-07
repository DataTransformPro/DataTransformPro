#include <catch2/catch_test_macros.hpp>

#include "plugin/PluginEntry.h"
#include "plugin/PluginLibrary.h"

#include "helper/ApplicationHelper.h"
#include "helper/SamplePluginHelper.h"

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

#ifdef DTP_OSX
TEST_CASE("PluginEntry equality - entries loaded from sample plugins", "[PluginEntry][SamplePlugins]") {
    auto app = createTestApplicationShared();
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());

    const PluginEntry* alpha = findSamplePlugin(library, "Sample Report Alpha");
    const PluginEntry* beta = findSamplePlugin(library, "Sample Report Beta");
    REQUIRE(alpha != nullptr);
    REQUIRE(beta != nullptr);

    // same interfaces, different name/description/version
    REQUIRE(alpha->implementedInterfaces == beta->implementedInterfaces);
    REQUIRE_FALSE(*alpha == *beta);

    PluginEntry copy = *alpha;
    REQUIRE(copy == *alpha);

    SECTION("a second load of the same directory yields equal entries") {
        PluginLibrary other(samplePluginPath());
        REQUIRE(other.load());
        REQUIRE(other.plugins().size() == library.plugins().size());
        for (std::size_t i = 0; i < library.plugins().size(); ++i) {
            REQUIRE(other.plugins()[i] == library.plugins()[i]);
        }
    }
}
#endif
