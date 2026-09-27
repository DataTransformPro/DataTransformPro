#include <iostream>
#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>
#include "math/DateAlgorithm.h"
#include <QDateTime>

using namespace dtp;

TEST_CASE("DateAlgorithm - basic", "[DateAlgorithm]") {
    DateAlgorithm algo;

    QDateTime now = QDateTime::currentDateTime();
    QDateTime yesterday = now.addDays(-1);
    QDateTime lastWeek = now.addDays(-7);

    algo.process(now);
    algo.process(lastWeek);
    algo.process(yesterday);

    algo.calculate();

    REQUIRE(algo.rows() == 3);
    REQUIRE(algo.oldest() == lastWeek);
    REQUIRE(algo.newest() == now);
}
