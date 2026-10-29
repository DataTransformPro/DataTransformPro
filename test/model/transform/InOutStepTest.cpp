#include <catch2/catch_test_macros.hpp>
#include <algorithm>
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

    TransformResult execute(std::vector<std::string_view>& inputRow) override { return {}; }
};

Order order(const DataFrameSpec& spec) {
    Order ids;
    for (const auto& field : spec.getFields()) {
        ids.push_back(field.id());
    }
    return ids;
}

Order names(const DataFrameSpec& spec) {
    Order result;
    for (const auto& field : spec.getFields()) {
        result.push_back(field.name());
    }
    return result;
}

// InOutStep is not movable, so clear an existing step. Removes the small.csv columns
void clearFields(InOutStep& step) {
    step.clearInputFields();
    step.clearOutputFields();
}

}  // namespace

TEST_CASE("InOutStep - new step copies dataframe columns", "[InOutStep]") {
    const TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());

    REQUIRE(step.id().starts_with("st-"));
    REQUIRE(3 == step.inputSize());
    REQUIRE(3 == step.outputSize());
    REQUIRE("small" == step.inputFields().name());
    REQUIRE("small" == step.outputFields().name());
    REQUIRE(Order{"name", "age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "age", "value"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - new step copies dataframe column types", "[InOutStep]") {
    const TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());

    for (const DataFrameSpec* spec : {&step.inputFields(), &step.outputFields()}) {
        const auto& fields = spec->getFields();
        REQUIRE(characterColumn == fields[0].type());
        REQUIRE(integerColumn == fields[1].type());
        REQUIRE(realColumn == fields[2].type());
    }
}

TEST_CASE("InOutStep - copied fields get unique ids", "[InOutStep]") {
    const TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());

    Order ids = order(step.inputFields());
    const Order outputIds = order(step.outputFields());
    ids.insert(ids.end(), outputIds.begin(), outputIds.end());
    std::ranges::sort(ids);

    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("InOutStep - null input dataframe throws", "[InOutStep]") {
    REQUIRE_THROWS_AS(TestInOutStep("inout", nullptr, loadSmallCsv()), std::invalid_argument);
}

TEST_CASE("InOutStep - null output dataframe throws", "[InOutStep]") {
    REQUIRE_THROWS_AS(TestInOutStep("inout", loadSmallCsv(), nullptr), std::invalid_argument);
}

TEST_CASE("InOutStep - add field appends after dataframe columns", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());

    step.addInputField(FieldSpec("in-1", "extra", integerColumn));

    REQUIRE(4 == step.inputSize());
    REQUIRE(3 == step.outputSize());
    REQUIRE(Order{"name", "age", "value", "extra"} == names(step.inputFields()));
}

TEST_CASE("InOutStep - remove copied dataframe column by id", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());
    const Id ageId = step.outputFields().getFields()[1].id();

    step.removeOutputField(ageId);

    REQUIRE(3 == step.inputSize());
    REQUIRE(Order{"name", "value"} == names(step.outputFields()));
}

TEST_CASE("InOutStep - add input and output fields", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());
    clearFields(step);

    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addInputField(FieldSpec("in-2", "b", realColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    REQUIRE(2 == step.inputSize());
    REQUIRE(1 == step.outputSize());
    REQUIRE(Order{"in-1", "in-2"} == order(step.inputFields()));
    REQUIRE(Order{"out-1"} == order(step.outputFields()));
}

TEST_CASE("InOutStep - remove input and output fields by id", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());
    clearFields(step);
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
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());
    clearFields(step);
    step.addInputField(FieldSpec("in-1", "a", integerColumn));
    step.addOutputField(FieldSpec("out-1", "c", dateColumn));

    step.removeInputField("out-1");  // output id, not in input
    step.removeOutputField("missing");

    REQUIRE(Order{"in-1"} == order(step.inputFields()));
    REQUIRE(Order{"out-1"} == order(step.outputFields()));
}

TEST_CASE("InOutStep - clear input and output separately", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());

    step.clearInputFields();

    REQUIRE(0 == step.inputSize());
    REQUIRE(3 == step.outputSize());

    step.clearOutputFields();

    REQUIRE(0 == step.outputSize());
}

TEST_CASE("InOutStep - fields keep insertion order", "[InOutStep]") {
    TestInOutStep step("inout", loadSmallCsv(), loadSmallCsv());
    clearFields(step);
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
