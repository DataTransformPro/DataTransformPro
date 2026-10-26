#include <catch2/catch_test_macros.hpp>
#include <string>
#include <type_traits>
#include <vector>

#include "model/transform/InOutStep.h"

using namespace dtp;

namespace {

using Order = std::vector<std::string>;

Order order(const DataFrameSpec& spec) {
    Order ids;
    for (const auto& field : spec.getFields()) {
        ids.push_back(field.id());
    }
    return ids;
}

}  // namespace

TEST_CASE("InOutStep - new step has empty input and output", "[InOutStep]") {
    const InOutStep step("inout");

    REQUIRE(step.id().starts_with("st-"));
    REQUIRE(0 == step.inputSize());
    REQUIRE(0 == step.outputSize());
    REQUIRE("input" == step.inputFields().name());
    REQUIRE("output" == step.outputFields().name());
    REQUIRE(step.inputFields().getFields().empty());
    REQUIRE(step.outputFields().getFields().empty());
}

TEST_CASE("InOutStep - add input and output fields", "[InOutStep]") {
    InOutStep step("inout");

    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addInputField(FieldSpec("in-2", "b", realColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    REQUIRE(2 == step.inputSize());
    REQUIRE(1 == step.outputSize());
    REQUIRE(Order{"in-1", "in-2"} == order(step.inputFields()));
    REQUIRE(Order{"out-1"} == order(step.outputFields()));
}

TEST_CASE("InOutStep - remove input and output fields by id", "[InOutStep]") {
    InOutStep step("inout");
    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addInputField(FieldSpec("in-2", "b", realColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    step.removeInputField("in-1");
    step.removeOutputField("out-1");

    REQUIRE(1 == step.inputSize());
    REQUIRE(0 == step.outputSize());
    REQUIRE(Order{"in-2"} == order(step.inputFields()));
}

TEST_CASE("InOutStep - remove with unknown id is no-op", "[InOutStep]") {
    InOutStep step("inout");
    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    step.removeInputField("out-1");  // output id, not in input
    step.removeOutputField("missing");

    REQUIRE(Order{"in-1"} == order(step.inputFields()));
    REQUIRE(Order{"out-1"} == order(step.outputFields()));
}

TEST_CASE("InOutStep - clear input and output separately", "[InOutStep]") {
    InOutStep step("inout");
    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    step.clearInputFields();

    REQUIRE(0 == step.inputSize());
    REQUIRE(Order{"out-1"} == order(step.outputFields()));

    step.clearOutputFields();

    REQUIRE(0 == step.outputSize());
}

TEST_CASE("InOutStep - fields keep insertion order", "[InOutStep]") {
    InOutStep step("inout");
    step.addOutputField(FieldSpec("c", "c", integerColumn));
    step.addOutputField(FieldSpec("a", "a", integerColumn));
    step.addOutputField(FieldSpec("b", "b", integerColumn));

    REQUIRE(Order{"c", "a", "b"} == order(step.outputFields()));
    REQUIRE("a" == step.outputFields().getFields()[1].name());
    REQUIRE(integerColumn == step.outputFields().getFields()[1].type());
}

TEST_CASE("InOutStep - is a TransformStep, not copyable/movable", "[InOutStep]") {
    REQUIRE(std::is_base_of_v<TransformStep, InOutStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<InOutStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<InOutStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<InOutStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<InOutStep>);
}
