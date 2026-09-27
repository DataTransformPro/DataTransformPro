#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "math/CategoryAlgorithm.h"

using namespace dtp;

CategoryPtr createCategory() {
    CategoryPtr animal = std::make_shared<Category>("animal");

    animal->addLabel("dog");
    animal->addLabel("cat");
    animal->addLabel("fish");
    animal->addLabel("goat");
    return animal;
}

TEST_CASE("CategoryAlgorithm - label counts", "[CategoryAlgorithm]") {
    CategoryAlgorithm algo("animals");

    algo.process("dog");
    algo.process("dog");
    algo.process("dog");
    algo.process("dog");
    algo.process("cat");
    algo.process("cat");
    algo.process("fish");
    algo.process("goat");
    algo.process("goat");
    algo.process("goat");

    algo.calculate();
    std::vector<StringCount> counts = algo.labelCounts();
    REQUIRE(counts.size() == 4);

    REQUIRE(algo.rows() == 10);
    REQUIRE(counts[0].count == 4);  // dogs
    REQUIRE(counts[1].count == 3);  // goats
    REQUIRE(counts[2].count == 2);  // cats
    REQUIRE(counts[3].count == 1);  // fish
}

TEST_CASE("CategoryAlgorithm - label percenatges", "[CategoryAlgorithm]") {
    CategoryAlgorithm algo("animals");

    algo.process("dog");
    algo.process("dog");
    algo.process("dog");
    algo.process("dog");
    algo.process("cat");
    algo.process("cat");
    algo.process("fish");
    algo.process("goat");
    algo.process("goat");
    algo.process("goat");

    algo.calculate();
    std::vector<StringPercentage> percent = algo.labelPercentages();
    REQUIRE(percent.size() == 4);

    REQUIRE(algo.rows() == 10);
    REQUIRE(percent[0].count == 40.0);  // dogs
    REQUIRE(percent[1].count == 30.0);  // goats
    REQUIRE(percent[2].count == 20.0);  // cats
    REQUIRE(percent[3].count == 10.0);  // fish
}
