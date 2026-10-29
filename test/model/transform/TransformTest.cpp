#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <memory>
#include <type_traits>

#include "model/transform/ReorderStep.h"
#include "model/transform/Transform.h"

#include "../../helper/PreferenceHelper.h"
#include "helper/LoadHelper.h"
#include "model/transform/MapStep.h"

using namespace dtp;

namespace {

DataFramePtr inputFrame() {
    return std::make_shared<DataFrame>(std::filesystem::path(REPO_DIR) / "data" / "small.csv", standardPreferences());
}

std::filesystem::path outputFrame() {
    return std::filesystem::path(REPO_DIR) / "temp" / "transformed.csv";
}

}  // namespace

TEST_CASE("Transform - new transform has no steps", "[Transform]") {
    const Transform transform(inputFrame(), outputFrame());

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - addStep", "[Transform]") {
    Transform transform(inputFrame(), outputFrame());

    transform.addStep(std::make_unique<MapStep>("first", loadSmallCsv(), loadSmallCsv()));
    transform.addStep(std::make_unique<ReorderStep>("second", loadSmallCsv(), loadSmallCsv()));

    REQUIRE(2 == transform.size());
}

TEST_CASE("Transform - addStep ignores null", "[Transform]") {
    Transform transform(inputFrame(), outputFrame());

    transform.addStep(nullptr);

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - removeStep by id", "[Transform]") {
    Transform transform(inputFrame(), outputFrame());
    auto first = std::make_unique<MapStep>("first", loadSmallCsv(), loadSmallCsv());
    auto second = std::make_unique<MapStep>("second", loadSmallCsv(), loadSmallCsv());
    const Id firstId = first->id();
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    transform.removeStep(firstId);

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - removeStep with unknown id is no-op", "[Transform]") {
    Transform transform(inputFrame(), outputFrame());
    transform.addStep(std::make_unique<MapStep>("first", loadSmallCsv(), loadSmallCsv()));

    transform.removeStep("missing");

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - not copyable or movable", "[Transform]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_copy_assignable_v<Transform>);
    REQUIRE_FALSE(std::is_move_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_move_assignable_v<Transform>);
}
