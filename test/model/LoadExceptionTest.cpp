#include <catch2/catch_test_macros.hpp>

#include "model/LoadException.h"

using namespace dtp;

TEST_CASE("LoadException - const char* constructor stores message", "[LoadException]") {
    LoadException ex("cannot read file");

    REQUIRE(std::string(ex.error()) == "cannot read file");
    REQUIRE(ex.errorStr() == "cannot read file");
    REQUIRE(std::string(ex.what()) == "cannot read file");
}

TEST_CASE("LoadException - std::string constructor stores message", "[LoadException]") {
    std::string msg = "/tmp/input.csv";
    LoadException ex(msg);

    REQUIRE(std::string(ex.error()) == msg);
    REQUIRE(ex.errorStr() == msg);
    REQUIRE(std::string(ex.what()) == msg);
}

TEST_CASE("LoadException - is a std::exception", "[LoadException]") {
    LoadException ex("oops");

    const std::exception& base = ex;
    REQUIRE(std::string(base.what()) == "oops");
}
