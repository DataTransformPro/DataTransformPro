#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "model/dataframe/Conversion.h"

using namespace dtp;

TEST_CASE("doubleIsInteger - yes", "[Convert]") {
    bool result = doubleIsInteger(123.0000);
    REQUIRE(true == result);
}

TEST_CASE("doubleIsInteger - no", "[Convert]") {
    bool result = doubleIsInteger(123.1);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsInteger - marginal", "[Convert]") {
    bool result = doubleIsInteger(123.00000001);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsLong - yes", "[Convert]") {
    bool result = doubleIsLong(123.0000);
    REQUIRE(true == result);
}

TEST_CASE("doubleIsLong - no", "[Convert]") {
    bool result = doubleIsLong(123.1);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsLong - marginal", "[Convert]") {
    bool result = doubleIsLong(123.00000001);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsInteger/doubleIsLong - non-finite", "[Convert]") {
    for (const double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()}) {
        REQUIRE_FALSE(doubleIsInteger(value));
        REQUIRE_FALSE(doubleIsLong(value));
    }
}
