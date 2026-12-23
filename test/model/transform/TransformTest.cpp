#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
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

// each test writes its own file, so one test's execute() never empties another test's output
std::filesystem::path outputFrame(const std::string& fileName) {
    return std::filesystem::path(REPO_DIR) / "temp" / fileName;
}

std::string readFile(const std::filesystem::path& path) {
    std::ifstream in(path);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

}  // namespace

TEST_CASE("Transform - new transform has no steps", "[Transform]") {
    const Transform transform(inputFrame(), outputFrame("transform_no_steps.csv"));

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - each transform owns its own pipeline", "[Transform]") {
    const Transform first("first");
    const Transform second("second");

    REQUIRE(first.pipeline());
    REQUIRE(second.pipeline());
    REQUIRE(first.pipeline() != second.pipeline());
}

TEST_CASE("Transform - addStep", "[Transform]") {
    Transform transform(inputFrame(), outputFrame("transform_add_step.csv"));

    transform.addStep(std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv())));
    transform.addStep(std::make_unique<ReorderStep>("second", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv())));

    REQUIRE(2 == transform.size());
}

TEST_CASE("Transform - addStep ignores null", "[Transform]") {
    Transform transform(inputFrame(), outputFrame("transform_add_null_step.csv"));

    transform.addStep(nullptr);

    REQUIRE(0 == transform.size());
}

TEST_CASE("Transform - removeStep by id", "[Transform]") {
    Transform transform(inputFrame(), outputFrame("transform_remove_step.csv"));
    auto first = std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    auto second = std::make_unique<MapStep>("second", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id firstId = first->id();
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    transform.removeStep(firstId);

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - removeStep with unknown id is no-op", "[Transform]") {
    Transform transform(inputFrame(), outputFrame("transform_remove_unknown_step.csv"));
    transform.addStep(std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv())));

    transform.removeStep("missing");

    REQUIRE(1 == transform.size());
}

TEST_CASE("Transform - execute runs chained steps", "[Transform]") {
    Transform transform(loadSmallCsv(), outputFrame("transform_chained_steps.csv"));
    auto first = std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    first->map(0, 2);
    auto second = std::make_unique<MapStep>("second", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    second->map(2, 2);
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    TransformResultPtr result = transform.execute();
    REQUIRE(result->success);
    // input quotes are kept as-is in the output
    REQUIRE(",,\"serge\"\n,,\"kathy\"\n,,\"paul\"\n" == readFile(outputFrame("transform_chained_steps.csv")));
}

TEST_CASE("Transform - execute feeds step output to next step", "[Transform]") {
    Transform transform(loadSmallCsv(), outputFrame("transform_step_output_to_next.csv"));
    // first step narrows each row to 1 value
    auto first = std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    first->clearOutputFields();
    first->addOutputField(std::make_shared<FieldSpec>("out-1", "out-1", integerColumn));
    first->map(0, 0);
    // second step reads input position 2, which a 1 value row does not have
    auto second = std::make_unique<MapStep>("second", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    second->map(2, 0);
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    const TransformResultPtr result = transform.execute();

    REQUIRE_FALSE(result->success);
    REQUIRE("second" == result->stepName);
    REQUIRE(transform.id() == result->transformId);
    REQUIRE(1 == result->row);
}

TEST_CASE("Transform - failed step result names the transform", "[Transform]") {
    Transform transform(loadSmallCsv(), outputFrame("transform_failed_step_name.csv"));
    transform.setName("my transform");
    // the first step narrows each row to 1 value, so the second step's read at position 2 fails
    auto first = std::make_unique<MapStep>("first", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    first->clearOutputFields();
    first->addOutputField(std::make_shared<FieldSpec>("out-1", "out-1", integerColumn));
    first->map(0, 0);
    auto second = std::make_unique<MapStep>("second", transform.pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    second->map(2, 0);
    const Id stepId = second->id();
    transform.addStep(std::move(first));
    transform.addStep(std::move(second));

    const TransformResultPtr result = transform.execute();

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE_FALSE(result->message.empty());
    REQUIRE(stepId == result->stepId);
    REQUIRE("my transform" == result->transformName);
}

TEST_CASE("Transform - each execute returns a new result", "[Transform]") {
    Transform transform(loadSmallCsv(), outputFrame("transform_new_result.csv"));

    REQUIRE(transform.execute() != transform.execute());
}

TEST_CASE("Transform - not copyable or movable", "[Transform]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_copy_assignable_v<Transform>);
    REQUIRE_FALSE(std::is_move_constructible_v<Transform>);
    REQUIRE_FALSE(std::is_move_assignable_v<Transform>);
}
