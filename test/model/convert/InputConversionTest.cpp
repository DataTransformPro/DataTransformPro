#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"

#include "model/convert/InputConversion.h"
#include "model/convert/InputMapping.h"

using namespace dtp;

TEST_CASE("InputConversion basics", "[InputConversion]") {
    InputMapping map1(1, characterColumn, characterColumn);
    InputMapping map2(2, characterColumn, dateColumn, "yyyy-MM-dd HH:mm:ss");
    InputConversion conv;
    conv.addMapping(map1);
    conv.addMapping(map2);

    std::vector<InputMapping> mappings = conv.mappings();
    REQUIRE(mappings.size() == 2);
    REQUIRE(map1 == mappings[0]);
    REQUIRE(map2 == mappings[1]);
}

TEST_CASE("InputConversion copy", "[InputConversion]") {
    InputMapping map1(0, characterColumn, characterColumn);
    InputMapping map2(1, characterColumn, dateColumn, "yyyy-MM-dd HH:mm:ss");
    InputConversion conv;
    conv.addMapping(map1);
    conv.addMapping(map2);

    InputConversion conv2 = conv;
    REQUIRE(conv2 == conv);
    REQUIRE(conv2.mappings().size() == 2);
    REQUIRE(conv2.mappings()[0] == conv.mappings()[0]);
}

TEST_CASE("InputConversion empty", "[InputConversion]") {
    InputConversion conv;
    REQUIRE(conv.empty());

    conv.addMapping(InputMapping(0, characterColumn, characterColumn));
    REQUIRE_FALSE(conv.empty());
}

TEST_CASE("InputConversion addMapping by fields", "[InputConversion]") {
    InputConversion conv;
    conv.addMapping(2, characterColumn, dateColumn, "yyyy-MM-dd");

    REQUIRE(conv.mappings().size() == 1);
    REQUIRE(conv.mappings()[0].column() == 2);
    REQUIRE(conv.mappings()[0].input() == characterColumn);
    REQUIRE(conv.mappings()[0].output() == dateColumn);
    REQUIRE(conv.mappings()[0].dateFormat() == "yyyy-MM-dd");
}

TEST_CASE("InputConversion copy assignment", "[InputConversion]") {
    InputConversion conv;
    conv.addMapping(InputMapping(0, characterColumn, characterColumn));

    InputConversion conv2;
    conv2.addMapping(InputMapping(1, characterColumn, dateColumn, "yyyy-MM-dd"));
    conv2 = conv;

    REQUIRE(conv2 == conv);
    REQUIRE(conv2.mappings().size() == 1);
}

TEST_CASE("InputConversion move construction", "[InputConversion]") {
    InputMapping map1(0, characterColumn, characterColumn);
    InputConversion conv;
    conv.addMapping(map1);

    InputConversion conv2 = std::move(conv);
    REQUIRE(conv2.mappings().size() == 1);
    REQUIRE(conv2.mappings()[0] == map1);
}

TEST_CASE("InputConversion move assignment", "[InputConversion]") {
    InputMapping map1(0, characterColumn, characterColumn);
    InputConversion conv;
    conv.addMapping(map1);

    InputConversion conv2;
    conv2.addMapping(InputMapping(1, characterColumn, dateColumn, "yyyy-MM-dd"));
    conv2 = std::move(conv);

    REQUIRE(conv2.mappings().size() == 1);
    REQUIRE(conv2.mappings()[0] == map1);
}

TEST_CASE("InputConversion inequality on differing mappings", "[InputConversion]") {
    InputConversion conv1;
    conv1.addMapping(InputMapping(0, characterColumn, characterColumn));

    InputConversion conv2;
    conv2.addMapping(InputMapping(1, characterColumn, dateColumn, "yyyy-MM-dd"));

    REQUIRE_FALSE(conv1 == conv2);
}

TEST_CASE("InputConversion inequality on differing sizes", "[InputConversion]") {
    InputMapping map1(0, characterColumn, characterColumn);
    InputConversion conv1;
    conv1.addMapping(map1);

    InputConversion conv2;
    conv2.addMapping(map1);
    conv2.addMapping(InputMapping(1, characterColumn, dateColumn, "yyyy-MM-dd"));

    REQUIRE_FALSE(conv1 == conv2);
}
