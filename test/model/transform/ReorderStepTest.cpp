#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "model/transform/ReorderStep.h"

#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

using Order = std::vector<std::string>;

// ReorderStep is not movable, so fill an existing step. Replaces the small.csv columns with known ids
void addOutputFields(ReorderStep& step) {
    step.clearOutputFields();
    for (const char* id : {"a", "b", "c", "d"}) {
        step.addOutputField(std::make_shared<FieldSpec>(id, id, integerColumn));
    }
}

Order ids(const DataFrameSpec& spec) {
    Order result;
    for (const auto& field : spec.getFields()) {
        result.push_back(field->id());
    }
    return result;
}

Order order(const ReorderStep& step) {
    return ids(step.outputFields());
}

}  // namespace

TEST_CASE("ReorderStep - move field forward", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("a", 2);

    REQUIRE(Order{"b", "c", "a", "d"} == order(step));
}

TEST_CASE("ReorderStep - move first field to last", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("a", 3);

    REQUIRE(Order{"b", "c", "d", "a"} == order(step));
}

TEST_CASE("ReorderStep - move field backward", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("d", 1);

    REQUIRE(Order{"a", "d", "b", "c"} == order(step));
}

TEST_CASE("ReorderStep - move last field to first", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("d", 0);

    REQUIRE(Order{"d", "a", "b", "c"} == order(step));
}

TEST_CASE("ReorderStep - move to same position is no-op", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("b", 1);

    REQUIRE(Order{"a", "b", "c", "d"} == order(step));
}

TEST_CASE("ReorderStep - move past end is no-op", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    step.moveField("a", 4);

    REQUIRE(Order{"a", "b", "c", "d"} == order(step));
}

TEST_CASE("ReorderStep - move unknown field throws", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);

    REQUIRE_THROWS_AS(step.moveField("missing", 1), std::out_of_range);
    REQUIRE(Order{"a", "b", "c", "d"} == order(step));
}

TEST_CASE("ReorderStep - move does not change size or input", "[ReorderStep]") {
    ReorderStep step("reorder", loadSmallCsv(), loadSmallCsv());
    addOutputFields(step);
    const Order inputIds = ids(step.inputFields());

    step.moveField("a", 2);

    REQUIRE(4 == step.outputSize());
    REQUIRE(inputIds == ids(step.inputFields()));
}

TEST_CASE("ReorderStep - is an InOutStep, not copyable/movable", "[ReorderStep]") {
    REQUIRE(std::is_base_of_v<InOutStep, ReorderStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<ReorderStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<ReorderStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<ReorderStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<ReorderStep>);
}
