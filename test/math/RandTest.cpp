#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "math/Rand.h"

using namespace dtp;

TEST_CASE("randomProbability stays within the half-open range 0 to 1", "[Rand]") {
    for (int i = 0; i < 1000; i++) {
        double p = randomProbability();
        REQUIRE(p >= 0.0);
        REQUIRE(p < 1.0);
    }
}

TEST_CASE("randomProbability is not constant across calls", "[Rand]") {
    double first = randomProbability();
    bool sawDifferentValue = false;
    for (int i = 0; i < 100; i++) {
        if (randomProbability() != first) {
            sawDifferentValue = true;
            break;
        }
    }
    REQUIRE(sawDifferentValue);
}

TEST_CASE("randomSize32 stays within the inclusive range 0 to max", "[Rand]") {
    for (int i = 0; i < 1000; i++) {
        size32 v = randomSize32(10);
        REQUIRE(v <= 10);
    }
}

TEST_CASE("randomSize32 with max 0 always returns 0", "[Rand]") {
    for (int i = 0; i < 50; i++) {
        REQUIRE(randomSize32(0) == 0);
    }
}

// Regression test: randomSize32()'s distribution bound is reset via param() on every call
// (see Rand.cpp) - it must not silently keep using whatever max was passed on this thread's
// first-ever call and ignore max on every later call.
TEST_CASE("randomSize32 respects a new max on every call, not just the first", "[Rand]") {
    for (int i = 0; i < 200; i++) {
        REQUIRE(randomSize32(3) <= 3);
    }

    bool sawLargeValue = false;
    for (int i = 0; i < 2000; i++) {
        if (randomSize32(1000000) > 3) {
            sawLargeValue = true;
            break;
        }
    }
    REQUIRE(sawLargeValue);

    // and switching back to a small max must shrink the range again
    for (int i = 0; i < 200; i++) {
        REQUIRE(randomSize32(3) <= 3);
    }
}

TEST_CASE("randomSize64 stays within the inclusive range 0 to max", "[Rand]") {
    for (int i = 0; i < 1000; i++) {
        size64 v = randomSize64(10);
        REQUIRE(v <= 10);
    }
}

TEST_CASE("randomSize64 with max 0 always returns 0", "[Rand]") {
    for (int i = 0; i < 50; i++) {
        REQUIRE(randomSize64(0) == 0);
    }
}

// Regression test: randomSize64()'s distribution bound is reset via param() on every call
// (see Rand.cpp) - it must not silently keep using whatever max was passed on this thread's
// first-ever call and ignore max on every later call.
TEST_CASE("randomSize64 respects a new max on every call, not just the first", "[Rand]") {
    for (int i = 0; i < 200; i++) {
        REQUIRE(randomSize64(3) <= 3);
    }

    bool sawLargeValue = false;
    for (int i = 0; i < 2000; i++) {
        if (randomSize64(1000000) > 3) {
            sawLargeValue = true;
            break;
        }
    }
    REQUIRE(sawLargeValue);

    for (int i = 0; i < 200; i++) {
        REQUIRE(randomSize64(3) <= 3);
    }
}

TEST_CASE("seedRandom makes randomSize64 reproducible on the same thread", "[Rand]") {
    seedRandom(11);
    std::vector<size64> first;
    for (int i = 0; i < 20; i++) first.push_back(randomSize64(1000000000ULL));

    seedRandom(11);
    std::vector<size64> second;
    for (int i = 0; i < 20; i++) second.push_back(randomSize64(1000000000ULL));

    REQUIRE(first == second);
}

TEST_CASE("seedRandom makes randomProbability reproducible on the same thread", "[Rand]") {
    seedRandom(42);
    std::vector<double> first;
    for (int i = 0; i < 20; i++) first.push_back(randomProbability());

    seedRandom(42);
    std::vector<double> second;
    for (int i = 0; i < 20; i++) second.push_back(randomProbability());

    REQUIRE(first == second);
}

TEST_CASE("seedRandom makes randomSize32 reproducible on the same thread", "[Rand]") {
    seedRandom(7);
    std::vector<size32> first;
    for (int i = 0; i < 20; i++) first.push_back(randomSize32(1000));

    seedRandom(7);
    std::vector<size32> second;
    for (int i = 0; i < 20; i++) second.push_back(randomSize32(1000));

    REQUIRE(first == second);
}

TEST_CASE("seedRandom with different seeds produces different values", "[Rand]") {
    seedRandom(1);
    double a = randomProbability();

    seedRandom(2);
    double b = randomProbability();

    REQUIRE(a != b);
}
