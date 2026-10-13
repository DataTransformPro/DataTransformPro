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
    const std::vector<LabelStatistic>& stats = algo.labelStatistics();
    REQUIRE(stats.size() == 4);

    REQUIRE(algo.rows() == 10);
    REQUIRE(stats[0].label == "dog");
    REQUIRE(stats[0].count == 4);
    REQUIRE(stats[0].percent == 40.0);
    REQUIRE(stats[1].label == "goat");
    REQUIRE(stats[1].percent == 30.0);
    REQUIRE(stats[2].label == "cat");
    REQUIRE(stats[2].percent == 20.0);
    REQUIRE(stats[3].label == "fish");
    REQUIRE(stats[3].percent == 10.0);
}

// 1/10000 and 2/10000 both round to 0.0%, which used to let the separately-sorted percentage
// vector reorder those labels relative to the count vector
TEST_CASE("CategoryAlgorithm - percentages stay paired with counts when rounding ties", "[CategoryAlgorithm]") {
    CategoryAlgorithm algo("animals");

    for (int i = 0; i < 9997; i++) algo.process("dog");
    algo.process("ant");
    algo.process("zebra");
    algo.process("zebra");

    algo.calculate();
    const std::vector<LabelStatistic>& stats = algo.labelStatistics();
    REQUIRE(stats.size() == 3);

    REQUIRE(stats[1].label == "zebra");
    REQUIRE(stats[1].count == 2);
    REQUIRE(stats[2].label == "ant");
    REQUIRE(stats[2].count == 1);
    REQUIRE(stats[1].percent == stats[2].percent);

    // counts and statistics agree on label order
    const std::vector<StringCount> counts = algo.labelCounts();
    for (size_t i = 0; i < stats.size(); i++) REQUIRE(counts[i].value == stats[i].label);
}
