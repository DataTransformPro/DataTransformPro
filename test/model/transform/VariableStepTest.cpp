#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

#include "model/transform/VariableStep.h"

using namespace dtp;

TEST_CASE("VariableStep - constructor sets name and type", "[VariableStep]") {
    const VariableStep step("variables", std::make_shared<Pipeline>(nullptr));

    REQUIRE("variables" == step.name());
    REQUIRE_FALSE(step.id().empty());
    REQUIRE(StepType::VARIABLE == step.type());
}

TEST_CASE("VariableStep - null pipeline throws", "[VariableStep]") {
    REQUIRE_THROWS_AS(VariableStep("variables", nullptr), std::invalid_argument);
}

TEST_CASE("VariableStep - addVariable stores it in the pipeline", "[VariableStep]") {
    const PipelinePtr pipeline = std::make_shared<Pipeline>(nullptr);
    VariableStep step("variables", pipeline);

    REQUIRE(step.addVariable(std::make_shared<FieldSpec>("v1", "total", integerColumn)));

    REQUIRE(pipeline->variable("v1"));
    REQUIRE(pipeline->value("v1"));
    REQUIRE(std::holds_alternative<std::monostate>(*pipeline->value("v1")));
}

TEST_CASE("VariableStep - addVariable rejects null and same name", "[VariableStep]") {
    const PipelinePtr pipeline = std::make_shared<Pipeline>(nullptr);
    VariableStep step("variables", pipeline);
    REQUIRE(step.addVariable(std::make_shared<FieldSpec>("v1", "total", integerColumn)));

    REQUIRE_FALSE(step.addVariable(nullptr));
    REQUIRE_FALSE(step.addVariable(std::make_shared<FieldSpec>("v2", "total", realColumn)));

    REQUIRE(1 == pipeline->variables().size());
}

TEST_CASE("VariableStep - execute does not copy the row", "[VariableStep]") {
    const PipelinePtr pipeline = std::make_shared<Pipeline>(nullptr);
    VariableStep step("variables", pipeline);
    REQUIRE(step.addVariable(std::make_shared<FieldSpec>("v1", "total", integerColumn)));
    REQUIRE(pipeline->setValue("v1", int64{5}));
    std::vector<std::string_view> input{"a", "", "c"};
    std::vector<std::string> output{"old", "old", "old", "old"};

    // the first call creates the runtime, later calls do nothing: neither one copies the row
    for (int call = 0; call < 2; ++call) {
        REQUIRE(nullptr == step.execute(nullptr, input, output));

        REQUIRE(std::vector<std::string_view>{"a", "", "c"} == input);
        REQUIRE(std::vector<std::string>{"old", "old", "old", "old"} == output);
    }
    REQUIRE(VariableValue{int64{5}} == *pipeline->value("v1"));
}

TEST_CASE("VariableStep - not copyable or movable", "[VariableStep]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<VariableStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<VariableStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<VariableStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<VariableStep>);
}
