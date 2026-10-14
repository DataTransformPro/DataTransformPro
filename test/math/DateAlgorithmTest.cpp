#include "math/DateAlgorithm.h"

#include <QDateTime>

#include <catch2/catch_test_macros.hpp>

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

TEST_CASE("DateAlgorithm - invalid date before valid ones", "[DateAlgorithm]") {
    DateAlgorithm algo;

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime lastWeek = now.addDays(-7);

    algo.process(QDateTime());
    algo.process(now);
    algo.process(lastWeek);
    algo.calculate();

    REQUIRE(algo.rows() == 2);
    REQUIRE(algo.invalidCount() == 1);
    REQUIRE(algo.valid());
    REQUIRE(algo.oldest() == lastWeek);
    REQUIRE(algo.newest() == now);
}
