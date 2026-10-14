#include <algorithm>
#include <cmath>
#include <limits>

#include <catch2/catch_test_macros.hpp>

#include "math/KernelDensityAlgorithm.h"
#include "math/KernelDensityEstimator.h"

using namespace dtp;

TEST_CASE("KernelDensityAlgorithm - not valid before calculate", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(5.0);
    algo.process(6.0);
    REQUIRE_FALSE(algo.valid());
    REQUIRE(algo.result() != nullptr);
    REQUIRE(algo.result()->empty());
}

TEST_CASE("KernelDensityAlgorithm - valid after calculate with 2 or more samples", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(5.0);
    algo.process(6.0);
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result()->size() == KernelDensityEstimator::GRID_POINTS);
}

TEST_CASE("KernelDensityAlgorithm - processNA is a no-op", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.processNA();
    algo.process(5.0);
    algo.processNA();
    algo.process(6.0);
    algo.processNA();

    algo.calculate();
    REQUIRE(algo.valid());
    REQUIRE(algo.result()->size() == KernelDensityEstimator::GRID_POINTS);
}

TEST_CASE("KernelDensityAlgorithm - process accepts all numeric overloads", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;

    algo.process(static_cast<short>(1));
    algo.process(static_cast<size16>(2));
    algo.process(static_cast<int>(3));
    algo.process(static_cast<size32>(4));
    algo.process(static_cast<long long>(5));
    algo.process(6.0f);
    algo.process(7.0);

    algo.calculate();
    REQUIRE(algo.valid());

    const DensityVectorPtr curve = algo.result();
    REQUIRE(curve != nullptr);
    REQUIRE(curve->size() == KernelDensityEstimator::GRID_POINTS);
    for (const auto& point : *curve) {
        REQUIRE(point.estimate > 0.0);
    }
}

TEST_CASE("KernelDensityAlgorithm - fewer than 2 samples leaves the curve empty", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(5.0);

    REQUIRE_NOTHROW(algo.calculate());
    REQUIRE_FALSE(algo.valid());
    REQUIRE(algo.result()->empty());
}

TEST_CASE("KernelDensityAlgorithm - non-finite samples are ignored", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(5.0);
    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.process(std::numeric_limits<double>::infinity());

    algo.calculate();
    REQUIRE_FALSE(algo.valid());
}

// constant data has no spread for Sheather-Jones, so the estimator falls back to Scott's rule
TEST_CASE("KernelDensityAlgorithm - all samples equal still produces a curve", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(3.0);
    algo.process(3.0);

    algo.calculate();
    REQUIRE(algo.valid());
    const DensityVectorPtr curve = algo.result();
    REQUIRE(curve->size() == KernelDensityEstimator::GRID_POINTS);
    REQUIRE(std::ranges::all_of(*curve, [](const KdePoint& p) { return p.estimate > 0.0; }));

    // symmetric about the constant value, so the peak is the grid point closest to it
    const auto peak = std::ranges::max_element(*curve, {}, &KdePoint::estimate);
    REQUIRE(std::fabs(peak->x - 3.0) < (curve->back().x - curve->front().x) / 100.0);
}

TEST_CASE("KernelDensityAlgorithm - a curve already returned is not changed by a later calculate", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(1.0);
    algo.process(2.0);
    algo.calculate();
    const DensityVectorPtr first = algo.result();
    const KdePoint firstPoint = first->front();

    algo.process(100.0);
    algo.calculate();

    REQUIRE(algo.result() != first);
    REQUIRE(first->size() == KernelDensityEstimator::GRID_POINTS);
    REQUIRE(first->front().x == firstPoint.x);
    REQUIRE(first->front().estimate == firstPoint.estimate);
}
