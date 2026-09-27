#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "catch2/matchers/catch_matchers_floating_point.hpp"
#include "math/Math.h"

using namespace dtp;

static double MARGIN = 0.000001;

TEST_CASE("roundTo 1 - no decimal places", "[roundTo]") {
    double result = roundTo(1.23456789, 1);
    REQUIRE_THAT(result, Catch::Matchers::WithinAbs(1.0, MARGIN));
}

TEST_CASE("roundTo 0.1 - 1 decimal places", "[roundTo]") {
    double result = roundTo(1.23456789, 0.1);
    REQUIRE_THAT(result, Catch::Matchers::WithinAbs(1.2, MARGIN));
}

TEST_CASE("roundTo 0.01 - 2 decimal places", "[roundTo]") {
    double result = roundTo(1.23456789, 0.01);
    REQUIRE_THAT(result, Catch::Matchers::WithinAbs(1.23, MARGIN));
}

TEST_CASE("roundTo 0.001 - 3 decimal places", "[roundTo]") {
    double result = roundTo(1.23456789, 0.001);
    REQUIRE_THAT(result, Catch::Matchers::WithinAbs(1.235, MARGIN));
}
