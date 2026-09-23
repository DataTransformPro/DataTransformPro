#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "math/CategoryAlgorithm.h"

CategoryPtr createCategory() {
    CategoryPtr animal = std::make_shared<Category>("animal");

    animal->addLabel("dog");
    animal->addLabel("cat");
    animal->addLabel("fish");
    animal->addLabel("goat");
    return animal;
}

TEST_CASE("CategoryAlgorithm - label counts", "[CategoryAlgorithm]") {
    CategoryPtr animals = createCategory();
    CategoryAlgorithm algo(animals);

    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("cat"));
    algo.process(animals->getIndex("cat"));
    algo.process(animals->getIndex("fish"));
    algo.process(animals->getIndex("goat"));
    algo.process(animals->getIndex("goat"));
    algo.process(animals->getIndex("goat"));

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
    CategoryPtr animals = createCategory();
    CategoryAlgorithm algo(animals);

    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("dog"));
    algo.process(animals->getIndex("cat"));
    algo.process(animals->getIndex("cat"));
    algo.process(animals->getIndex("fish"));
    algo.process(animals->getIndex("goat"));
    algo.process(animals->getIndex("goat"));
    algo.process(animals->getIndex("goat"));

    algo.calculate();
    std::vector<StringPercentage> percent = algo.labelPercentages();
    REQUIRE(percent.size() == 4);

    REQUIRE(algo.rows() == 10);
    REQUIRE(percent[0].count == 40.0);  // dogs
    REQUIRE(percent[1].count == 30.0);  // goats
    REQUIRE(percent[2].count == 20.0);  // cats
    REQUIRE(percent[3].count == 10.0);  // fish
}
