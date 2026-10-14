#include "math/DateAlgorithm.h"

#include <QDateTime>
#include <QtTest/qtestcase.h>

#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"

#include <iostream>

using namespace dtp;

TEST_CASE("DateAlgorithm - basic", "[DateAlgorithm]") {
    DateAlgorithm algo;

    QDateTime now = QDateTime::currentDateTimeUtc();
    QDateTime yesterday = now.addDays(-1);
    QDateTime lastWeek = now.addDays(-7);

    algo.process(now);
    algo.process(lastWeek);
    algo.process(yesterday);

    algo.calculate();

    REQUIRE(algo.rows() == 3);
    REQUIRE(algo.valid());
    REQUIRE(algo.oldest() == lastWeek);
    REQUIRE(algo.newest() == now);
}

TEST_CASE("DateAlgorithm - no valid dates", "[DateAlgorithm]") {
    DateAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(QDateTime());
    algo.calculate();

    REQUIRE(algo.rows() == 0);
    REQUIRE(algo.invalidCount() == 1);
    REQUIRE_FALSE(algo.valid());
    REQUIRE_FALSE(algo.oldest().isValid());
    REQUIRE_FALSE(algo.newest().isValid());
}
