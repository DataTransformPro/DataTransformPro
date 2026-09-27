#include <stdexcept>
#include <catch2/catch_test_macros.hpp>

#include "math/KernelDensityAlgorithm.h"

using namespace dtp;

TEST_CASE("KernelDensityAlgorithm - valid is false with fewer than 2 samples", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(5.0);
    REQUIRE_FALSE(algo.valid());
}

TEST_CASE("KernelDensityAlgorithm - valid is true with 2 or more samples", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(5.0);
    algo.process(6.0);

    REQUIRE(algo.valid());
}

TEST_CASE("KernelDensityAlgorithm - processNA is a no-op", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.processNA();
    algo.process(5.0);
    algo.processNA();
    algo.process(6.0);
    algo.processNA();

    REQUIRE(algo.valid());
    algo.calculate();
    REQUIRE(algo.result() != nullptr);
    REQUIRE(algo.result()->size() == 2);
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

    REQUIRE(algo.valid());

    algo.calculate();
    DensityVectorPtr curve = algo.result();

    REQUIRE(curve != nullptr);
    REQUIRE(curve->size() == 7);
    for (const auto& point : *curve) {
        REQUIRE(point.estimate > 0.0);
    }
}

TEST_CASE("KernelDensityAlgorithm - calculate throws for fewer than 2 samples", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(5.0);

    REQUIRE_THROWS_AS(algo.calculate(), std::invalid_argument);
}

TEST_CASE("KernelDensityAlgorithm - calculate throws when all samples are equal", "[KernelDensityAlgorithm]") {
    KernelDensityAlgorithm algo;
    algo.process(3.0);
    algo.process(3.0);

    REQUIRE_THROWS_AS(algo.calculate(), std::invalid_argument);
}
