#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

#include "core/Global.h"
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

TEST_CASE("doubleIsInt64 - yes", "[Convert]") {
    bool result = doubleIsInt64(123.0000);
    REQUIRE(true == result);
}

TEST_CASE("doubleIsInt64 - no", "[Convert]") {
    bool result = doubleIsInt64(123.1);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsInt64 - marginal", "[Convert]") {
    bool result = doubleIsInt64(123.00000001);
    REQUIRE(false == result);
}

TEST_CASE("doubleIsInteger/doubleIsInt64 - non-finite", "[Convert]") {
    for (const double value : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()}) {
        REQUIRE_FALSE(doubleIsInteger(value));
        REQUIRE_FALSE(doubleIsInt64(value));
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

TEST_CASE("doubleIsInt64 - int64 range bounds", "[Convert]") {
    // -min is the exclusive upper limit (9223372036854775808.0); max itself isn't representable
    // as a double
    const double limit = -static_cast<double>(std::numeric_limits<int64>::min());
    const double int64Min = std::numeric_limits<int64>::min();

    REQUIRE_FALSE(doubleIsInt64(limit));
    REQUIRE(doubleIsInt64(std::nextafter(limit, 0.0)));
    REQUIRE(doubleIsInt64(int64Min));
    REQUIRE_FALSE(doubleIsInt64(std::nextafter(int64Min, -std::numeric_limits<double>::infinity())));
}
