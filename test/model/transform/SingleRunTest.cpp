#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "helper/LoadHelper.h"
#include "model/transform/MapStep.h"
#include "model/transform/SingleRun.h"

using namespace dtp;

namespace {

// each test writes its own file, so one test's execute() never empties another test's output
std::filesystem::path outputFrame(const std::string& fileName) {
    return std::filesystem::path(REPO_DIR) / "temp" / fileName;
}

TransformPtr makeTransform(const std::string& fileName) {
    auto transform = std::make_shared<Transform>(loadSmallCsv(), outputFrame(fileName));
    auto step = std::make_unique<MapStep>("map", transform->pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step->map(0, 0);
    transform->addStep(std::move(step));
    return transform;
}

// the first step narrows each row to 1 value, so the second step's read at position 2 fails
TransformPtr makeFailingTransform(const std::string& fileName) {
    auto transform = std::make_shared<Transform>(loadSmallCsv(), outputFrame(fileName));
    auto first = std::make_unique<MapStep>("first", transform->pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    first->clearOutputFields();
    first->addOutputField(std::make_shared<FieldSpec>("out-1", "out-1", integerColumn));
    first->map(0, 0);
    auto second = std::make_unique<MapStep>("second", transform->pipeline(), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    second->map(2, 0);
    transform->addStep(std::move(first));
    transform->addStep(std::move(second));
    return transform;
}

}  // namespace

TEST_CASE("SingleRun - null transform throws", "[SingleRun]") {
    REQUIRE_THROWS_AS(SingleRun(nullptr), std::runtime_error);
}

TEST_CASE("SingleRun - new run has an id and no result", "[SingleRun]") {
    const SingleRun run(makeTransform("single_run_new.csv"));

    REQUIRE_FALSE(run.id().empty());
    REQUIRE(nullptr == run.result());
}

TEST_CASE("SingleRun - each run has its own id", "[SingleRun]") {
    const TransformPtr transform = makeTransform("single_run_ids.csv");
    const SingleRun first(transform);
    const SingleRun second(transform);

    REQUIRE(first.id() != second.id());
}

TEST_CASE("SingleRun - execute stores the successful result", "[SingleRun]") {
    SingleRun run(makeTransform("single_run_success.csv"));

    const TransformResultPtr result = run.execute();

    REQUIRE(result);
    REQUIRE(result->success);
    REQUIRE(result == run.result());
}

TEST_CASE("SingleRun - execute stores the failed result", "[SingleRun]") {
    const TransformPtr transform = makeFailingTransform("single_run_failure.csv");
    SingleRun run(transform);

    const TransformResultPtr result = run.execute();

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE("second" == result->stepName);
    REQUIRE(transform->id() == result->transformId);
    REQUIRE(result == run.result());
}

TEST_CASE("SingleRun - execute again replaces the result", "[SingleRun]") {
    SingleRun run(makeTransform("single_run_replace.csv"));

    const TransformResultPtr first = run.execute();
    const TransformResultPtr second = run.execute();

    REQUIRE(first != second);
    REQUIRE(second == run.result());
}

TEST_CASE("SingleRun - not copyable or movable", "[SingleRun]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<SingleRun>);
    REQUIRE_FALSE(std::is_copy_assignable_v<SingleRun>);
    REQUIRE_FALSE(std::is_move_constructible_v<SingleRun>);
    REQUIRE_FALSE(std::is_move_assignable_v<SingleRun>);
}
