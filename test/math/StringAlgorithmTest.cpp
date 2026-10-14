#include "math/StringAlgorithm.h"

#include <catch2/catch_test_macros.hpp>

#include <list>

using namespace dtp;

namespace {
void processAll(StringAlgorithm& algo, const std::list<std::string>& values) {
    for (const auto& v : values) algo.process(v);
}
}  // namespace

TEST_CASE("string algo basic", "[StringAlgorithm]") {
    StringAlgorithm algo;

    std::list<std::string> values = {"tom", "adam", ""};

    processAll(algo, values);
    algo.calculate();

    REQUIRE(algo.shortest() == 0);
    REQUIRE(algo.longest() == 4);
    REQUIRE(algo.emptyCount() == 1);
}

TEST_CASE("string algo empty", "[StringAlgorithm]") {
    StringAlgorithm algo;

    std::list<std::string> values = {"", "", ""};

    processAll(algo, values);
    algo.calculate();

    REQUIRE(algo.shortest() == 0);
    REQUIRE(algo.longest() == 0);
    REQUIRE(algo.emptyCount() == values.size());
}

TEST_CASE("string algo - no data", "[StringAlgorithm]") {
    StringAlgorithm algo;

    std::list<std::string> values;

    processAll(algo, values);
    algo.calculate();

    REQUIRE(algo.shortest() == 0);
    REQUIRE(algo.longest() == 0);
    REQUIRE(algo.emptyCount() == 0);
}

TEST_CASE("string algo - identical", "[StringAlgorithm]") {
    StringAlgorithm algo;

    std::list<std::string> values = {"12", "12", "12"};

    processAll(algo, values);
    algo.calculate();

    REQUIRE(algo.shortest() == 2);
    REQUIRE(algo.longest() == 2);
    REQUIRE(algo.emptyCount() == 0);
}

TEST_CASE("string algo - basic commonValues", "[StringAlgorithm]") {
    StringAlgorithm algo;

    std::list<std::string> values = {"cat", "cat", "cat", "dog"};

    processAll(algo, values);
    algo.calculate();

    auto common = algo.commonValues();

    REQUIRE(common.size() == 2);

    REQUIRE(common.front().value == "cat");
    REQUIRE(common.front().count == 3);
    REQUIRE(common.back().value == "dog");
    REQUIRE(common.back().count == 1);
}

TEST_CASE("string algo - top 3 commonest values", "[StringAlgorithm]") {
    StringAlgorithm algo(3);

    std::list<std::string> values = {"cat", "cat", "cat", "cat", "cat", "dog", "dog", "dog", "bee", "bee", "wasp", "seal", "chicken"};

    processAll(algo, values);

    algo.calculate();

    auto common = algo.commonValues();

    REQUIRE(common.size() == 3);

    REQUIRE(common[0].value == "cat");
    REQUIRE(common[0].count == 5);
    REQUIRE(common[1].value == "dog");
    REQUIRE(common[1].count == 3);
    REQUIRE(common[2].value == "bee");
    REQUIRE(common[2].count == 2);
}

TEST_CASE("string algo - all same commonest values", "[StringAlgorithm]") {
    StringAlgorithm algo(3);

    std::list<std::string> values = {"cat", "dog", "bee", "wasp", "seal"};

    processAll(algo, values);

    algo.calculate();

    auto common = algo.commonValues();

    REQUIRE(common.size() == 3);

    // equal counts - ties broken alphabetically (descending) for deterministic ordering
    REQUIRE(common[0].value == "wasp");
    REQUIRE(common[0].count == 1);
    REQUIRE(common[1].value == "seal");
    REQUIRE(common[1].count == 1);
    REQUIRE(common[2].value == "dog");
    REQUIRE(common[2].count == 1);
}
