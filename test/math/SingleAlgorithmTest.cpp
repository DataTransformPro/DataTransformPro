#include <list>
#include <catch2/catch_test_macros.hpp>

#include "math/SumAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"

using namespace dtp;

namespace {
template <typename Algorithm>
void processAll(Algorithm& algo, std::list<int> values) {
    for (auto v : values) algo.process(v);
}
}  // namespace

TEST_CASE("sum algo basic", "[SumAlgorithm]") {
    SumAlgorithm algo;

    processAll(algo, {1, 2, 3});
    algo.calculate();

    REQUIRE(algo.result() == 6);
}

TEST_CASE("sum algo empty", "[SumAlgorithm]") {
    SumAlgorithm algo;

    processAll(algo, {});
    algo.calculate();

    REQUIRE(algo.result() == DTP_DOUBLE_UNDEFINED);
}

TEST_CASE("sum algo - all numeric overloads", "[SumAlgorithm]") {
    SumAlgorithm algo;

    algo.process(static_cast<short>(1));
    algo.process(static_cast<size16>(2));
    algo.process(static_cast<int>(3));
    algo.process(static_cast<size32>(4));
    algo.process(static_cast<long long>(5));
    algo.process(6.0f);
    algo.process(7.0);

    REQUIRE(algo.result() == 28);
}

TEST_CASE("sum algo - processNA is a no-op", "[SumAlgorithm]") {
    SumAlgorithm algo;

    algo.processNA();
    algo.process(2);
    algo.processNA();
    algo.process(4);

    REQUIRE(algo.result() == 6);
}

TEST_CASE("sum algo - valid", "[SumAlgorithm]") {
    SumAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(5);
    REQUIRE(algo.valid());
}

TEST_CASE("mean algo empty", "[MeanAlgorithm]") {
    MeanAlgorithm algo;

    processAll(algo, {});
    algo.calculate();

    REQUIRE(algo.result() == DTP_DOUBLE_UNDEFINED);
}

TEST_CASE("mean algo basic", "[MeanAlgorithm]") {
    MeanAlgorithm algo;

    processAll(algo, {2, 4});
    algo.calculate();

    REQUIRE(algo.result() == 3);
}

TEST_CASE("median algo basic", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    processAll(algo, {2, 3, 4});
    algo.calculate();

    REQUIRE(algo.result() == 3);
}

TEST_CASE("median algo basic 2", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    processAll(algo, {2, 4});
    algo.calculate();

    REQUIRE(algo.result() == 3);
}

TEST_CASE("median algo single value", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    processAll(algo, {2});
    algo.calculate();

    REQUIRE(algo.result() == 2);
}

TEST_CASE("median algo empty", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    processAll(algo, {});
    algo.calculate();

    REQUIRE(algo.result() == DTP_DOUBLE_UNDEFINED);
}

TEST_CASE("median algo - all numeric overloads", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    algo.process(static_cast<short>(1));
    algo.process(static_cast<size16>(2));
    algo.process(static_cast<int>(3));
    algo.process(static_cast<size32>(4));
    algo.process(static_cast<long long>(5));
    algo.process(6.0f);
    algo.process(7.0);
    algo.calculate();

    REQUIRE(algo.result() == 4);
}

TEST_CASE("median algo - processNA is a no-op", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    algo.processNA();
    algo.process(2);
    algo.processNA();
    algo.process(4);
    algo.calculate();

    REQUIRE(algo.result() == 3);
}

TEST_CASE("median algo - valid false before calculate or when empty", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.calculate();
    REQUIRE_FALSE(algo.valid());
}

TEST_CASE("median algo - valid true after calculate with data", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    algo.process(2);
    algo.calculate();

    REQUIRE(algo.valid());
}
