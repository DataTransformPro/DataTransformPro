#include <limits>
#include <list>
#include <catch2/catch_test_macros.hpp>

#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/SumAlgorithm.h"

using namespace dtp;

// edge cases
TEST_CASE("Max - single zero", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Max - all numeric overloads", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.process(1);
    algo.process(static_cast<size16>(5));
    algo.process(static_cast<int>(3));
    algo.process(static_cast<size32>(9));
    algo.process(static_cast<long long>(2));
    algo.process(4.0f);
    algo.process(7.0);

    REQUIRE(algo.result() == 9);
}

TEST_CASE("Max - processNA is a no-op", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.processNA();
    algo.process(3);
    algo.processNA();
    algo.process(7);

    REQUIRE(algo.result() == 7);
}

TEST_CASE("Max - valid", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(-5);
    REQUIRE(algo.valid());
}

TEST_CASE("Max - calculate is a no-op", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    algo.process(5);
    algo.calculate();

    REQUIRE(algo.result() == 5);
}

// max's "no data yet" sentinel is -Infinity - a column that legitimately contains only
// -Infinity must not be misreported as invalid just because the result equals that sentinel
TEST_CASE("Max - valid when the only value processed is -Infinity", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    algo.process(-std::numeric_limits<double>::infinity());

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == -std::numeric_limits<double>::infinity());
}

TEST_CASE("Min - single zero", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Min - all numeric overloads", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.process(static_cast<short>(5));
    algo.process(static_cast<size16>(1));
    algo.process(static_cast<int>(9));
    algo.process(static_cast<size32>(3));
    algo.process(static_cast<long long>(7));
    algo.process(2.0f);
    algo.process(4.0);

    REQUIRE(algo.result() == 1);
}

TEST_CASE("Min - processNA is a no-op", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.processNA();
    algo.process(9);
    algo.processNA();
    algo.process(3);

    REQUIRE(algo.result() == 3);
}

TEST_CASE("Min - valid", "[MinAlgorithm]") {
    MinAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(5);
    REQUIRE(algo.valid());
}

TEST_CASE("Min - calculate is a no-op", "[MinAlgorithm]") {
    MinAlgorithm algo;
    algo.process(5);
    algo.calculate();

    REQUIRE(algo.result() == 5);
}

// min's "no data yet" sentinel is DTP_DOUBLE_MAX - a column that legitimately contains that
// exact value must not be misreported as invalid just because the result equals the sentinel
TEST_CASE("Min - valid when the only value processed equals the sentinel DTP_DOUBLE_MAX", "[MinAlgorithm]") {
    MinAlgorithm algo;
    algo.process(std::numeric_limits<double>::max());

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::max());
}

TEST_CASE("Sum - single zero", "[SumAlgorithm]") {
    SumAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Mean - single zero", "[MeanAlgorithm]") {
    MeanAlgorithm algo;

    algo.process(0);
    algo.calculate();
    REQUIRE(0 == algo.result());
}

// mean's "no data yet" sentinel (DTP_DOUBLE_UNDEFINED) is +Infinity - a column whose mean
// legitimately computes to +Infinity must not be misreported as invalid
TEST_CASE("Mean - valid when the computed mean is +Infinity", "[MeanAlgorithm]") {
    MeanAlgorithm algo;
    algo.process(std::numeric_limits<double>::infinity());
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::infinity());
}

TEST_CASE("Median - single zero", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    algo.process(0);
    algo.calculate();
    REQUIRE(0 == algo.result());
}

// median's "no data yet" sentinel (DTP_DOUBLE_UNDEFINED) is +Infinity - a column whose median
// legitimately is +Infinity must not be misreported as invalid
TEST_CASE("Median - valid when the computed median is +Infinity", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    algo.process(std::numeric_limits<double>::infinity());
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::infinity());
}

TEST_CASE("Median - odd count, unsorted", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {9.0, 1.0, 7.0, 3.0, 5.0}) algo.process(v);
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 5.0);
}

TEST_CASE("Median - even count, unsorted, averages the two middle values", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {8.0, 2.0, 6.0, 4.0}) algo.process(v);
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 5.0);
}

TEST_CASE("Median - duplicate values", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {3.0, 3.0, 1.0, 3.0, 9.0}) algo.process(v);
    algo.calculate();
    REQUIRE(algo.result() == 3.0);

    MedianAlgorithm even;
    for (double v : {2.0, 2.0, 2.0, 2.0}) even.process(v);
    even.calculate();
    REQUIRE(even.result() == 2.0);
}
