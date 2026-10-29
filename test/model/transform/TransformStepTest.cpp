#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "model/transform/TransformStep.h"

using namespace dtp;

namespace {

// TransformStep is abstract
class TestStep : public TransformStep {
   public:
    using TransformStep::TransformStep;

    TransformResult execute(std::vector<std::string_view>& inputRow) override { return {}; }
};

}  // namespace

TEST_CASE("TransformStep - constructor generates id", "[TransformStep]") {
    const TestStep step("step");

    REQUIRE(step.id().starts_with("st-"));
}

TEST_CASE("TransformStep - each step has its own id", "[TransformStep]") {
    const TestStep first("first");
    const TestStep second("second");

    REQUIRE(first.id() != second.id());
}

TEST_CASE("TransformStep - not copyable or movable", "[TransformStep]") {
    REQUIRE(std::has_virtual_destructor_v<TransformStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<TransformStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<TransformStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<TransformStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<TransformStep>);
}
