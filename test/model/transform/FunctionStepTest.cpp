#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "model/transform/FunctionStep.h"

using namespace dtp;

namespace {

// FunctionStep is abstract
class TestStep : public FunctionStep {
   public:
    using FunctionStep::FunctionStep;

    // any value: these tests do not use the step type
    StepType type() const override { return StepType::MAP; }

    TransformResultPtr execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override { return nullptr; }
};

}  // namespace

TEST_CASE("FunctionStep - constructor generates id", "[FunctionStep]") {
    const TestStep step("step");

    REQUIRE(step.id().starts_with("st-"));
}

TEST_CASE("FunctionStep - each step has its own id", "[FunctionStep]") {
    const TestStep first("first");
    const TestStep second("second");

    REQUIRE(first.id() != second.id());
}

TEST_CASE("FunctionStep - not copyable or movable", "[FunctionStep]") {
    REQUIRE(std::has_virtual_destructor_v<FunctionStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<FunctionStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<FunctionStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<FunctionStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<FunctionStep>);
}
