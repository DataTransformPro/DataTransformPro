#include <catch2/catch_test_macros.hpp>

#include <QLocale>

#include "qt/QtUtil.h"

using namespace dtp;

// expected values come from the system locale (as thousandsSeparator() does), so the
// tests pass whatever the decimal point / group separator is (e.g. de_DE "3.333,33")

TEST_CASE("format double as string", "[format numbers]") {
    double n = 1.1234;
    QString s = thousandsSeparator(n);
    REQUIRE(s == QLocale().toString(1.12, 'f', 2));
}

TEST_CASE("format double 2 as string", "[format numbers]") {
    double n = 1 / 3.0;
    QString s = thousandsSeparator(n);
    REQUIRE(s == QLocale().toString(0.33, 'f', 2));
}

TEST_CASE("format double large as string", "[format numbers]") {
    double n = 10000 / 3.0;
    QString s = thousandsSeparator(n);
    REQUIRE(s == QLocale().toString(3333.33, 'f', 2));
}

TEST_CASE("format int string", "[format numbers]") {
    int n = 1234;
    QString s = thousandsSeparatorInt(n);
    REQUIRE(s == QLocale().toString(1234));
}
