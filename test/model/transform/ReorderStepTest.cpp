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
using Positions = std::vector<size32>;
using Values = std::vector<std::string>;

Order ids(const DataFrameSpec& spec) {
    Order result;
    for (const auto& field : spec.fields()) {
        result.push_back(field->id());
    }
    return result;
}

Order order(const ReorderStep& step) {
    return ids(step.outputFields());
}

}  // namespace

TEST_CASE("ReorderStep - move field forward", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[0], 1);

    REQUIRE(Order{start[1], start[0], start[2]} == order(step));
}

TEST_CASE("ReorderStep - move first field to last", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[0], 2);

    REQUIRE(Order{start[1], start[2], start[0]} == order(step));
}

TEST_CASE("ReorderStep - move field backward", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[2], 1);

    REQUIRE(Order{start[0], start[2], start[1]} == order(step));
}

TEST_CASE("ReorderStep - move last field to first", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[2], 0);

    REQUIRE(Order{start[2], start[0], start[1]} == order(step));
}

TEST_CASE("ReorderStep - move to same position is no-op", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[1], 1);

    REQUIRE(start == order(step));
}

TEST_CASE("ReorderStep - move past end is no-op", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[0], 3);

    REQUIRE(start == order(step));
}

TEST_CASE("ReorderStep - move unknown field throws", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    REQUIRE_THROWS_AS(step.moveField("missing", 1), std::out_of_range);
    REQUIRE(start == order(step));
}

TEST_CASE("ReorderStep - move does not change size or input", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order inputIds = ids(step.inputFields());

    step.moveField(step.outputField(0)->id(), 2);

    REQUIRE(3 == step.outputSize());
    REQUIRE(inputIds == ids(step.inputFields()));
}

TEST_CASE("ReorderStep - new step keeps input order", "[ReorderStep]") {
    const ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(Positions{0, 1, 2} == step.inputPositions());
}

TEST_CASE("ReorderStep - move field moves its input position", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);

    step.moveField(start[0], 2);
    step.moveField(start[2], 0);

    REQUIRE(Order{start[2], start[1], start[0]} == order(step));
    REQUIRE(Positions{2, 1, 0} == step.inputPositions());
}

TEST_CASE("ReorderStep - remove output field drops its position", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Order start = order(step);
    step.moveField(start[0], 2);

    step.removeOutputField(start[2]);
    step.removeOutputField("missing");

    REQUIRE(Order{start[1], start[0]} == order(step));
    REQUIRE(Positions{1, 0} == step.inputPositions());
}

TEST_CASE("ReorderStep - remove input field removes its output", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.moveField(step.outputField(0)->id(), 2);
    const Id ageOutput = step.outputField(0)->id();
    const Id nameOutput = step.outputField(2)->id();

    // input 1 (age) is read by output 0; input 2 shifts down to 1
    step.removeInputField(step.inputField(1)->id());

    REQUIRE(Order{step.outputField(0)->id(), nameOutput} == order(step));
    REQUIRE(ageOutput != step.outputField(0)->id());
    REQUIRE(Positions{1, 0} == step.inputPositions());
    REQUIRE(2 == step.inputSize());

    step.removeInputField("missing");
    REQUIRE(Positions{1, 0} == step.inputPositions());
}

TEST_CASE("ReorderStep - clear fields clears positions", "[ReorderStep]") {
    ReorderStep inputCleared("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    inputCleared.clearInputFields();
    REQUIRE(inputCleared.inputPositions().empty());
    REQUIRE(0 == inputCleared.outputSize());

    ReorderStep outputCleared("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    outputCleared.clearOutputFields();
    REQUIRE(outputCleared.inputPositions().empty());
    REQUIRE(3 == outputCleared.inputSize());
}

TEST_CASE("ReorderStep - execute copies values in new order", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.moveField(step.outputField(0)->id(), 2);
    std::vector<std::string_view> input{"1", "2", "3"};

    // TODO should output contain old-4 value as well
    Values output{"old-1", "old-2", "old-3", "old-4"};

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(Values{"2", "3", "1"} == output);
}

TEST_CASE("ReorderStep - execute fails on short input row", "[ReorderStep]") {
    ReorderStep step("reorder", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    std::vector<std::string_view> input{"1", "2"};
    Values output;

    const TransformResultPtr result = step.execute(nullptr, input, output);

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE_FALSE(result->message.empty());
    REQUIRE(step.name() == result->stepName);
}

TEST_CASE("ReorderStep - is an InOutStep, not copyable/movable", "[ReorderStep]") {
    REQUIRE(std::is_base_of_v<InOutStep, ReorderStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<ReorderStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<ReorderStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<ReorderStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<ReorderStep>);
}
