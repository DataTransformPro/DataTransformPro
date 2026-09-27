#include <catch2/catch_test_macros.hpp>

#include "model/SaveException.h"

using namespace dtp;

TEST_CASE("SaveException - const char* constructor stores message", "[SaveException]") {
    SaveException ex("cannot write file");

    REQUIRE(std::string(ex.error()) == "cannot write file");
    REQUIRE(ex.errorStr() == "cannot write file");
    REQUIRE(std::string(ex.what()) == "cannot write file");
}

TEST_CASE("SaveException - std::string constructor stores message", "[SaveException]") {
    std::string msg = "/tmp/output.csv";
    SaveException ex(msg);

    REQUIRE(std::string(ex.error()) == msg);
    REQUIRE(ex.errorStr() == msg);
    REQUIRE(std::string(ex.what()) == msg);
}

TEST_CASE("SaveException - is a std::exception", "[SaveException]") {
    SaveException ex("oops");

    const std::exception& base = ex;
    REQUIRE(std::string(base.what()) == "oops");
}
