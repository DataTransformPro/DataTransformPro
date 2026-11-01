#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>

#include "model/transform/NumericFunction.h"

using namespace dtp;

namespace {

constexpr size32 MAX32 = std::numeric_limits<size32>::max();
constexpr size64 MAX64 = std::numeric_limits<size64>::max();
constexpr int MIN_INT = std::numeric_limits<int>::min();
constexpr int MAX_INT = std::numeric_limits<int>::max();

}  // namespace

TEST_CASE("NumericFunction - increment and decrement", "[NumericFunction]") {
    REQUIRE(6u == increment(5u));
    REQUIRE(4u == decrement(5u));
    REQUIRE(-1 == decrement(0));
    REQUIRE(2.5 == increment(1.5));
    REQUIRE(0.5 == decrement(1.5));
}

TEST_CASE("NumericFunction - increment/decrement out of range throws", "[NumericFunction]") {
    REQUIRE_THROWS_AS(increment(MAX32), std::overflow_error);
    REQUIRE_THROWS_AS(decrement(size32{0}), std::underflow_error);
    REQUIRE_THROWS_AS(increment(MAX_INT), std::overflow_error);
    REQUIRE_THROWS_AS(decrement(MIN_INT), std::underflow_error);
}

TEST_CASE("NumericFunction - add", "[NumericFunction]") {
    REQUIRE(5u == add(2u, 3u));
    REQUIRE(MAX64 == add(MAX64 - 1, size64{1}));
    REQUIRE(-1 == add(2, -3));
    REQUIRE(4.0 == add(1.5, 2.5));
}

TEST_CASE("NumericFunction - add out of range throws", "[NumericFunction]") {
    REQUIRE_THROWS_AS(add(MAX32, 1u), std::overflow_error);
    REQUIRE_THROWS_AS(add(MAX64, size64{1}), std::overflow_error);
    REQUIRE_THROWS_AS(add(MIN_INT, -1), std::underflow_error);
}

TEST_CASE("NumericFunction - subtract", "[NumericFunction]") {
    REQUIRE(2u == subtract(5u, 3u));
    REQUIRE(size64{0} == subtract(MAX64, MAX64));
    REQUIRE(5 == subtract(2, -3));
    REQUIRE(-1.0 == subtract(1.5, 2.5));
}

TEST_CASE("NumericFunction - subtract out of range throws", "[NumericFunction]") {
    REQUIRE_THROWS_AS(subtract(2u, 3u), std::underflow_error);
    REQUIRE_THROWS_AS(subtract(size64{0}, size64{1}), std::underflow_error);
    REQUIRE_THROWS_AS(subtract(MAX_INT, -1), std::overflow_error);
}

TEST_CASE("NumericFunction - integer sqrt rounds down", "[NumericFunction]") {
    REQUIRE(0u == squareRoot(0u));
    REQUIRE(1u == squareRoot(1u));
    REQUIRE(3u == squareRoot(9u));
    REQUIRE(3u == squareRoot(10u));
    REQUIRE(65535u == squareRoot(MAX32));
    REQUIRE(size64{4294967295} == squareRoot(MAX64));
    REQUIRE(size64{3037000499} == squareRoot(size64{9223372030926249001}));
    REQUIRE(size64{3037000498} == squareRoot(size64{9223372030926249000}));
}

TEST_CASE("NumericFunction - floating point sqrt", "[NumericFunction]") {
    REQUIRE(1.5 == squareRoot(2.25));
    REQUIRE(std::isnan(squareRoot(-1.0)));
}

TEST_CASE("NumericFunction - sqrt of negative integer throws", "[NumericFunction]") {
    REQUIRE_THROWS_AS(squareRoot(-4), std::domain_error);
}

TEST_CASE("NumericFunction - integer toString", "[NumericFunction]") {
    REQUIRE("0" == toString(0));
    REQUIRE("42" == toString(42));
    REQUIRE("-42" == toString(-42));
    REQUIRE("2147483647" == toString(MAX_INT));
    REQUIRE("-2147483648" == toString(MIN_INT));
    REQUIRE("4294967295" == toString(MAX32));
    REQUIRE("18446744073709551615" == toString(MAX64));
}

TEST_CASE("NumericFunction - floating point toString", "[NumericFunction]") {
    REQUIRE("1.5" == toString(1.5));
    REQUIRE("-1.5" == toString(-1.5));
    REQUIRE("100" == toString(100.0));
    REQUIRE("0" == toString(0.0));
    REQUIRE("0.1" == toString(0.1));
    REQUIRE("1e-07" == toString(1e-7));
    REQUIRE("1e+20" == toString(1e20));
    REQUIRE("1.5" == toString(1.5f));
    REQUIRE("nan" == toString(std::numeric_limits<double>::quiet_NaN()));
    REQUIRE("inf" == toString(std::numeric_limits<double>::infinity()));
    REQUIRE("-inf" == toString(-std::numeric_limits<double>::infinity()));
}

TEST_CASE("NumericFunction - toString round trips double", "[NumericFunction]") {
    for (const double value : {0.1, 1.0 / 3.0, 123456.789, -2.5e-300, std::numeric_limits<double>::max(),
                               std::numeric_limits<double>::denorm_min()}) {
        INFO(value);
        REQUIRE(value == std::strtod(toString(value).c_str(), nullptr));  // stod throws on subnormals
    }
}

TEST_CASE("NumericFunction - toBool", "[NumericFunction]") {
    REQUIRE_FALSE(toBool(0));
    REQUIRE_FALSE(toBool(0u));
    REQUIRE_FALSE(toBool(0.0));
    REQUIRE_FALSE(toBool(-0.0));
    REQUIRE_FALSE(toBool(0.0f));
    REQUIRE(toBool(1));
    REQUIRE(toBool(1u));
    REQUIRE(toBool(size64{1}));
    REQUIRE(toBool(1.0));
    REQUIRE(toBool(1.0f));
}

TEST_CASE("NumericFunction - toBool rejects values other than 0/1", "[NumericFunction]") {
    REQUIRE_THROWS_AS(toBool(2), std::domain_error);
    REQUIRE_THROWS_AS(toBool(-1), std::domain_error);
    REQUIRE_THROWS_AS(toBool(MAX64), std::domain_error);
    REQUIRE_THROWS_AS(toBool(MIN_INT), std::domain_error);
    REQUIRE_THROWS_AS(toBool(0.5), std::domain_error);
    REQUIRE_THROWS_AS(toBool(1.0000001), std::domain_error);
    REQUIRE_THROWS_AS(toBool(std::numeric_limits<double>::denorm_min()), std::domain_error);
    REQUIRE_THROWS_AS(toBool(std::numeric_limits<double>::infinity()), std::domain_error);
    REQUIRE_THROWS_AS(toBool(std::numeric_limits<double>::quiet_NaN()), std::domain_error);
    REQUIRE_THROWS_AS(toBool(std::numeric_limits<float>::quiet_NaN()), std::domain_error);
}
