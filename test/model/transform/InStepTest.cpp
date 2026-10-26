#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "model/transform/InStep.h"

using namespace dtp;

namespace {

// exposes the protected spec for testing
class TestInStep : public InStep {
   public:
    using InStep::InStep;

    const DataFrameSpec& input() const { return _input; }
};

}  // namespace

TEST_CASE("InStep - constructor sets input spec", "[InStep]") {
    const TestInStep step("dfs-1", "sales");

    REQUIRE("dfs-1" == step.input().id());
    REQUIRE("sales" == step.input().name());
    REQUIRE(0 == step.input().size());
}

TEST_CASE("InStep - not copyable or movable", "[InStep]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<InStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<InStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<InStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<InStep>);
}
