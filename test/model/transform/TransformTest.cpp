#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <type_traits>

#include "model/transform/ReorderStep.h"
#include "model/transform/Transform.h"

using namespace dtp;

TEST_CASE("Transform - new transform has no steps", "[Transform]") {
    const Transform transform;

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - addStep", "[Transform]") {
    Transform transform;

    transform.addStep(std::make_unique<TransformStep>("first"));
    transform.addStep(std::make_unique<ReorderStep>("second"));

    REQUIRE(2 == transform.size());
}

TEST_CASE("Transform - addStep ignores null", "[Transform]") {
    Transform transform;

    transform.addStep(nullptr);

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - removeStep by id", "[Transform]") {
    Transform transform;
    auto first = std::make_unique<TransformStep>("first");
    auto second = std::make_unique<TransformStep>("second");
    const Id firstId = first->id();
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    transform.removeStep(firstId);

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - removeStep with unknown id is no-op", "[Transform]") {
    Transform transform;
    transform.addStep(std::make_unique<TransformStep>("first"));

    transform.removeStep("missing");

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - not copyable or movable", "[Transform]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_copy_assignable_v<Transform>);
    REQUIRE_FALSE(std::is_move_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_move_assignable_v<Transform>);
}
