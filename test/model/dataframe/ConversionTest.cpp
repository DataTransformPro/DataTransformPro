#include <catch2/catch_test_macros.hpp>

#include <cmath>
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

TEST_CASE("doubleIsInteger - int range bounds", "[Convert]") {
    const double intMax = std::numeric_limits<int>::max();
    const double intMin = std::numeric_limits<int>::min();

    REQUIRE(doubleIsInteger(intMax));
    REQUIRE(doubleIsInteger(intMin));
    REQUIRE_FALSE(doubleIsInteger(intMax + 1.0));
    REQUIRE_FALSE(doubleIsInteger(intMin - 1.0));
}

TEST_CASE("doubleIsLong - long range bounds", "[Convert]") {
    // -min is the exclusive upper limit (9223372036854775808.0 for 64-bit long); max itself
    // isn't representable as a double when long is 64-bit
    const double limit = -static_cast<double>(std::numeric_limits<long>::min());
    const double longMin = std::numeric_limits<long>::min();

    REQUIRE_FALSE(doubleIsLong(limit));
    REQUIRE(doubleIsLong(std::nextafter(limit, 0.0)));
    REQUIRE(doubleIsLong(longMin));
    REQUIRE_FALSE(doubleIsLong(std::nextafter(longMin, -std::numeric_limits<double>::infinity())));
}
