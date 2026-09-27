#include <catch2/catch_test_macros.hpp>

#include "qt/QtUtil.h"

using namespace dtp;

TEST_CASE("format double as string", "[format numbers]") {
    double n = 1.1234;
    QString s = thousandsSeparator(n);
    REQUIRE(s == "1.12");
}

TEST_CASE("format double 2 as string", "[format numbers]") {
    double n = 1 / 3.0;
    QString s = thousandsSeparator(n);
    REQUIRE(s == "0.33");
}

TEST_CASE("format double large as string", "[format numbers]") {
    double n = 10000 / 3.0;
    QString s = thousandsSeparator(n);
    REQUIRE(s == "3,333.33");
}

TEST_CASE("format int string", "[format numbers]") {
    int n = 1234;
    QString s = thousandsSeparatorInt(n);
    REQUIRE(s == "1,234");
}
