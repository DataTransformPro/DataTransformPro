#include <catch2/catch_test_macros.hpp>

#include "math/MathException.h"

using namespace dtp;

TEST_CASE("MathException - const char* constructor stores message", "[MathException]") {
    MathException ex("bad input");

    REQUIRE(std::string(ex.error()) == "bad input");
    REQUIRE(ex.errorStr() == "bad input");
    REQUIRE(std::string(ex.what()) == "bad input");
}

TEST_CASE("MathException - std::string constructor stores message", "[MathException]") {
    std::string msg = "division by zero";
    MathException ex(msg);

    REQUIRE(std::string(ex.error()) == msg);
    REQUIRE(ex.errorStr() == msg);
    REQUIRE(std::string(ex.what()) == msg);
}

TEST_CASE("MathException - is a std::exception", "[MathException]") {
    MathException ex("oops");

    const std::exception& base = ex;
    REQUIRE(std::string(base.what()) == "oops");
}
