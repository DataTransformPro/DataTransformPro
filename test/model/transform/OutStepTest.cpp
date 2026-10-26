#include <catch2/catch_test_macros.hpp>
#include <type_traits>

#include "model/transform/OutStep.h"

using namespace dtp;

namespace {

// exposes the protected spec for testing
class TestOutStep : public OutStep {
   public:
    using OutStep::OutStep;

    const DataFrameSpec& output() const { return _output; }
};

}  // namespace

TEST_CASE("OutStep - constructor sets output spec", "[OutStep]") {
    const TestOutStep step("dfs-1", "result");

    REQUIRE("dfs-1" == step.output().id());
    REQUIRE("result" == step.output().name());
    REQUIRE(0 == step.output().size());
}

TEST_CASE("OutStep - not copyable or movable", "[OutStep]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<OutStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<OutStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<OutStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<OutStep>);
}
