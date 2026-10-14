#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <type_traits>

#include "qt/model/QtLoadException.h"

using namespace dtp;

TEST_CASE("QtLoadException - const char* message includes cause", "[QtLoadException]") {
    std::runtime_error cause("disk full");
    QtLoadException ex("load failed", cause);

    std::string what = ex.what();
    REQUIRE(what.find("load failed") != std::string::npos);
    REQUIRE(what.find("disk full") != std::string::npos);
}

TEST_CASE("QtLoadException - std::string message includes cause", "[QtLoadException]") {
    std::runtime_error cause("bad format");
    std::string msg = "parse failed";
    QtLoadException ex(msg, cause);

    std::string what = ex.what();
    REQUIRE(what.find("parse failed") != std::string::npos);
    REQUIRE(what.find("bad format") != std::string::npos);
}

TEST_CASE("QtLoadException - is a std::runtime_error", "[QtLoadException]") {
    std::runtime_error cause("cause");
    QtLoadException ex("msg", cause);

    STATIC_REQUIRE(std::is_base_of_v<std::runtime_error, QtLoadException>);
    const std::runtime_error& base = ex;
    REQUIRE(std::string(base.what()).find("msg") != std::string::npos);
}
