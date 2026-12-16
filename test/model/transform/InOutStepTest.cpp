#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "model/transform/InOutStep.h"

#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

using Order = std::vector<std::string>;

// InOutStep is abstract
class TestInOutStep : public InOutStep {
   public:
    using InOutStep::InOutStep;

    // any value: these tests do not use the step type
    StepType type() const override { return StepType::MAP; }

    TransformResultPtr execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override { return nullptr; }
};

Order order(const DataFrameSpec& spec) {
    Order ids;
    for (const auto& field : spec.fields()) {
        ids.push_back(field->id());
    }
    return ids;
}

Order names(const DataFrameSpec& spec) {
    Order result;
    for (const auto& field : spec.fields()) {
        result.push_back(field->name());
    }
    return result;
}

}  // namespace

TEST_CASE("InOutStep - new step copies dataframe columns", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.id().starts_with("st-"));
    REQUIRE(3 == step.inputSize());
    REQUIRE(3 == step.outputSize());
    REQUIRE("small" == step.inputFields().name());
    REQUIRE("small" == step.outputFields().name());
    REQUIRE(Order{"name", "age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "age", "value"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - new step copies dataframe column types", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    for (const DataFrameSpec* spec : {&step.inputFields(), &step.outputFields()}) {
        const auto& fields = spec->fields();
        REQUIRE(characterColumn == fields[0]->type());
        REQUIRE(integerColumn == fields[1]->type());
        REQUIRE(realColumn == fields[2]->type());
    }
}

TEST_CASE("InOutStep - copied fields get unique ids", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    Order ids = order(step.inputFields());
    const Order outputIds = order(step.outputFields());
    ids.insert(ids.end(), outputIds.begin(), outputIds.end());
    std::ranges::sort(ids);

    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("InOutStep - null input dataframe throws", "[InOutStep]") {
    REQUIRE_THROWS_AS(TestInOutStep("inout", makeDataFrameSpec(nullptr), makeDataFrameSpec(loadSmallCsv())), std::invalid_argument);
}

TEST_CASE("InOutStep - null output dataframe throws", "[InOutStep]") {
    REQUIRE_THROWS_AS(TestInOutStep("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(nullptr)), std::invalid_argument);
}

TEST_CASE("InOutStep - add field appends after dataframe columns", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.addOutputField(std::make_shared<FieldSpec>("out-1", "extra", integerColumn));

    REQUIRE(3 == step.inputSize());
    REQUIRE(4 == step.outputSize());
    REQUIRE(Order{"name", "age", "value", "extra"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - remove input and output fields by id", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id nameId = step.inputFields().fields()[0]->id();
    const Id ageId = step.outputFields().fields()[1]->id();

    step.removeInputField(nameId);
    step.removeOutputField(ageId);

    REQUIRE(Order{"age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "value"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - remove with unknown id is no-op", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id outputId = step.outputFields().fields()[0]->id();

    step.removeInputField(outputId);  // output id, not in input
    step.removeOutputField("missing");

    REQUIRE(Order{"name", "age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "age", "value"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - clear input and output separately", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.clearInputFields();

    REQUIRE(0 == step.inputSize());
    REQUIRE(3 == step.outputSize());

    step.clearOutputFields();

    REQUIRE(0 == step.outputSize());
}

TEST_CASE("InOutStep - fields keep insertion order", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.clearOutputFields();
    step.addOutputField(std::make_shared<FieldSpec>("c", "c", integerColumn));
    step.addOutputField(std::make_shared<FieldSpec>("a", "a", integerColumn));
    step.addOutputField(std::make_shared<FieldSpec>("b", "b", integerColumn));

    REQUIRE(Order{"c", "a", "b"} == order(step.outputFields()));
    REQUIRE("a" == step.outputFields().fields()[1]->name());
    REQUIRE(integerColumn == step.outputFields().fields()[1]->type());
}

TEST_CASE("InOutStep - field by index", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE("age" == step.inputField(1)->name());
    REQUIRE(integerColumn == step.inputField(1)->type());
    REQUIRE("value" == step.outputField(2)->name());
    REQUIRE(step.inputField(0)->id() != step.outputField(0)->id());
}

TEST_CASE("InOutStep - field by bad index throws", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.inputField(3), std::out_of_range);
    REQUIRE_THROWS_AS(step.outputField(3), std::out_of_range);
}

TEST_CASE("InOutStep - field by name", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.inputFields().fields()[2]->id() == step.inputField("value")->id());
    REQUIRE(step.outputFields().fields()[0]->id() == step.outputField("name")->id());
}

TEST_CASE("InOutStep - field by unknown name throws", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.inputField("missing"), std::out_of_range);
    REQUIRE_THROWS_AS(step.outputField("missing"), std::out_of_range);
}

TEST_CASE("InOutStep - field by duplicate name returns first", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id ageId = step.outputField(1)->id();
    step.addOutputField(std::make_shared<FieldSpec>("out-1", "age", realColumn));

    REQUIRE(ageId == step.outputField("age")->id());
}

TEST_CASE("InOutStep - fields by name returns all matches in order", "[InOutStep]") {
    TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id ageId = step.outputField(1)->id();
    step.addOutputField(std::make_shared<FieldSpec>("out-1", "age", realColumn));

    const std::vector<FieldSpecPtr> matches = step.outputFields("age");

    REQUIRE(2 == matches.size());
    REQUIRE(ageId == matches[0]->id());
    REQUIRE("out-1" == matches[1]->id());
    REQUIRE(1 == step.inputFields("age").size());
}

TEST_CASE("InOutStep - fields by unknown name is empty", "[InOutStep]") {
    const TestInOutStep step("inout", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.inputFields("missing").empty());
    REQUIRE(step.outputFields("missing").empty());
}

TEST_CASE("InOutStep - is a FunctionStep, not copyable/movable", "[InOutStep]") {
    REQUIRE(std::is_base_of_v<FunctionStep, InOutStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<InOutStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<InOutStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<InOutStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<InOutStep>);
}
