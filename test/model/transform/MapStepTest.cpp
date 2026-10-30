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

// MapStep is not movable, so fill an existing step. Replaces the small.csv output columns with known ids
void addOutputFields(MapStep& step) {
    step.clearOutputFields();
    for (const char* id : {"out-1", "out-2", "out-3"}) {
        step.addOutputField(std::make_shared<FieldSpec>(id, id, integerColumn));
    }
}

// id the ctor gave the small.csv input column at col
Id inputId(const MapStep& step, size32 col) {
    return step.inputFields().getFields()[col]->id();
}

}  // namespace

TEST_CASE("MapStep - new step has no mappings", "[MapStep]") {
    const MapStep step("map", loadSmallCsv(), loadSmallCsv());

    REQUIRE(step.mapping().empty());
    REQUIRE(step.mappingsFor(inputId(step, 0)).empty());
}

TEST_CASE("MapStep - map same output twice is no-op", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);

    step.map(nameId, "out-1");
    step.map(nameId, "out-1");

    REQUIRE(Ids{"out-1"} == step.mappingsFor(nameId));
}

TEST_CASE("MapStep - map several inputs", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    const Id ageId = inputId(step, 1);

    step.map(nameId, "out-1");
    step.map(ageId, "out-3");
    step.map(ageId, "out-2");

    REQUIRE(Ids{"out-1"} == step.mappingsFor(nameId));
    REQUIRE(Ids{"out-3", "out-2"} == step.mappingsFor(ageId));
    REQUIRE(step.mappingsFor(inputId(step, 2)).empty());
    REQUIRE(2 == step.mapping().size());
}

TEST_CASE("MapStep - map output from second input throws", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    const Id ageId = inputId(step, 1);
    step.map(nameId, "out-1");

    REQUIRE_THROWS_AS(step.map(ageId, "out-1"), std::invalid_argument);
    REQUIRE(Ids{"out-1"} == step.mappingsFor(nameId));
    REQUIRE(step.mappingsFor(ageId).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove mapping frees output for remap", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    const Id ageId = inputId(step, 1);
    step.map(nameId, "out-1");

    step.removeMapping(nameId, "out-1");
    step.map(ageId, "out-1");

    REQUIRE(step.mappingsFor(nameId).empty());
    REQUIRE(Ids{"out-1"} == step.mappingsFor(ageId));
}

TEST_CASE("MapStep - remove mapping keeps other outputs", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    step.map(nameId, "out-1");
    step.map(nameId, "out-2");
    step.map(nameId, "out-3");

    step.removeMapping(nameId, "out-2");

    REQUIRE(Ids{"out-1", "out-3"} == step.mappingsFor(nameId));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove last mapping drops input, keeps fields", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    step.map(nameId, "out-1");

    step.removeMapping(nameId, "out-1");

    REQUIRE(step.mapping().empty());
    REQUIRE(3 == step.inputSize());
    REQUIRE(3 == step.outputSize());
}

TEST_CASE("MapStep - remove unknown mapping is no-op", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    step.map(nameId, "out-1");

    step.removeMapping(inputId(step, 1), "out-1");
    step.removeMapping(nameId, "out-2");
    step.removeMapping("missing", "missing");

    REQUIRE(Ids{"out-1"} == step.mappingsFor(nameId));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - map unknown field throws", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);

    REQUIRE_THROWS_AS(step.map("missing", "out-1"), std::out_of_range);
    REQUIRE_THROWS_AS(step.map(nameId, "missing"), std::out_of_range);
    REQUIRE_THROWS_AS(step.map("out-1", nameId), std::out_of_range);
    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - remove input field removes its mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    const Id ageId = inputId(step, 1);
    step.map(nameId, "out-1");
    step.map(ageId, "out-2");

    step.removeInputField(nameId);

    REQUIRE(step.mappingsFor(nameId).empty());
    REQUIRE(Ids{"out-2"} == step.mappingsFor(ageId));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove output field removes its mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    const Id ageId = inputId(step, 1);
    step.map(nameId, "out-1");
    step.map(nameId, "out-2");
    step.map(ageId, "out-3");

    step.removeOutputField("out-2");
    step.removeOutputField("out-3");

    REQUIRE(Ids{"out-1"} == step.mappingsFor(nameId));
    REQUIRE(step.mappingsFor(ageId).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - clear fields removes all mappings", "[MapStep]") {
    MapStep inputCleared("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(inputCleared);
    inputCleared.map(inputId(inputCleared, 0), "out-1");
    inputCleared.clearInputFields();
    REQUIRE(inputCleared.mapping().empty());

    MapStep outputCleared("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(outputCleared);
    outputCleared.map(inputId(outputCleared, 0), "out-1");
    outputCleared.clearOutputFields();
    REQUIRE(outputCleared.mapping().empty());
}

TEST_CASE("MapStep - remove via InOutStep removes mappings", "[MapStep]") {
    MapStep step("map", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Id nameId = inputId(step, 0);
    step.map(nameId, "out-1");
    step.map(inputId(step, 1), "out-2");

    InOutStep& base = step;
    base.removeInputField(nameId);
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
