#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "model/transform/MapStep.h"

#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

using Ids = std::vector<std::string>;

// MapStep is not movable, so fill an existing step. Replaces the small.csv columns with known ids
void addFields(MapStep& step) {
    step.clearInputFields();
    step.clearOutputFields();
    for (const char* id : {"in-1", "in-2"}) {
        step.addInputField(FieldSpec(id, id, integerColumn));
    }
    for (const char* id : {"out-1", "out-2", "out-3"}) {
        step.addOutputField(FieldSpec(id, id, integerColumn));
    }
}

}  // namespace

TEST_CASE("MapStep - new step has no mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());

    step.map("in-1", "out-1");

    addFields(step);

    REQUIRE(step.mapping().empty());
    REQUIRE(step.mappingsFor("in-1").empty());
}

TEST_CASE("MapStep - map one input to many outputs", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);

    step.map("in-1", "out-2");
    step.map("in-1", "out-1");

    REQUIRE(Ids{"out-2", "out-1"} == step.mappingsFor("in-1"));
    REQUIRE(step.mappingsFor("in-2").empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - map same output twice is no-op", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);

    step.map("in-1", "out-1");
    step.map("in-1", "out-1");

    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-1"));
}

TEST_CASE("MapStep - map several inputs", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);

    step.map("in-1", "out-1");
    step.map("in-2", "out-2");
    step.map("in-2", "out-3");

    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-1"));
    REQUIRE(Ids{"out-2", "out-3"} == step.mappingsFor("in-2"));
    REQUIRE(2 == step.mapping().size());
}

TEST_CASE("MapStep - map output from second input throws", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");

    REQUIRE_THROWS_AS(step.map("in-2", "out-1"), std::invalid_argument);
    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-1"));
    REQUIRE(step.mappingsFor("in-2").empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove mapping frees output for remap", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");

    step.removeMapping("in-1", "out-1");
    step.map("in-2", "out-1");

    REQUIRE(step.mappingsFor("in-1").empty());
    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-2"));
}

TEST_CASE("MapStep - remove mapping keeps other outputs", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");
    step.map("in-1", "out-2");
    step.map("in-1", "out-3");

    step.removeMapping("in-1", "out-2");

    REQUIRE(Ids{"out-1", "out-3"} == step.mappingsFor("in-1"));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove last mapping drops input", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");

    step.removeMapping("in-1", "out-1");

    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - remove unknown mapping is no-op", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");

    step.removeMapping("in-2", "out-1");
    step.removeMapping("in-1", "out-2");
    step.removeMapping("missing", "missing");

    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-1"));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove mapping keeps fields", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");

    step.removeMapping("in-1", "out-1");

    REQUIRE(2 == step.inputSize());
    REQUIRE(3 == step.outputSize());
}

TEST_CASE("MapStep - map unknown field throws", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);

    REQUIRE_THROWS_AS(step.map("missing", "out-1"), std::out_of_range);
    REQUIRE_THROWS_AS(step.map("in-1", "missing"), std::out_of_range);
    REQUIRE_THROWS_AS(step.map("out-1", "in-1"), std::out_of_range);
    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - remove input field removes its mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");
    step.map("in-2", "out-2");

    step.removeInputField("in-1");

    REQUIRE(step.mappingsFor("in-1").empty());
    REQUIRE(Ids{"out-2"} == step.mappingsFor("in-2"));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove output field removes its mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");
    step.map("in-1", "out-2");
    step.map("in-2", "out-3");

    step.removeOutputField("out-2");
    step.removeOutputField("out-3");

    REQUIRE(Ids{"out-1"} == step.mappingsFor("in-1"));
    REQUIRE(step.mappingsFor("in-2").empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - clear fields removes all mappings", "[MapStep]") {
    MapStep inputCleared("map", loadSmallCsv(), loadSmallCsv());
    addFields(inputCleared);
    inputCleared.map("in-1", "out-1");
    inputCleared.clearInputFields();
    REQUIRE(inputCleared.mapping().empty());

    MapStep outputCleared("map", loadSmallCsv(), loadSmallCsv());
    addFields(outputCleared);
    outputCleared.map("in-1", "out-1");
    outputCleared.clearOutputFields();
    REQUIRE(outputCleared.mapping().empty());
}

TEST_CASE("MapStep - remove via InOutStep removes mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addFields(step);
    step.map("in-1", "out-1");
    step.map("in-2", "out-2");

    InOutStep& base = step;
    base.removeInputField("in-1");
    base.removeOutputField("out-2");

    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - is an InOutStep, not copyable/movable", "[MapStep]") {
    REQUIRE(std::is_base_of_v<InOutStep, MapStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<MapStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<MapStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<MapStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<MapStep>);
}
