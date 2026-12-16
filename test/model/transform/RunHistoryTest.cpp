#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "helper/LoadHelper.h"
#include "model/transform/RunHistory.h"
#include "model/transform/SingleRun.h"

using namespace dtp;

namespace {

TransformPtr makeTransform(const std::string& fileName) {
    return std::make_shared<Transform>(loadSmallCsv(), std::filesystem::path(REPO_DIR) / "temp" / fileName);
}

TransformResultPtr makeResult(const std::string& message) {
    auto result = std::make_shared<TransformResult>();
    result->message = message;
    return result;
}

}  // namespace

TEST_CASE("RunHistory - null transform throws", "[RunHistory]") {
    REQUIRE_THROWS_AS(RunHistory(nullptr), std::runtime_error);
}

TEST_CASE("RunHistory - new history keeps transform, no results", "[RunHistory]") {
    const TransformPtr transform = makeTransform("run_history_new.csv");
    const RunHistory history(transform);

    REQUIRE(transform == history.transform());
    REQUIRE(history.results().empty());
}

TEST_CASE("RunHistory - addResult keeps results in order", "[RunHistory]") {
    RunHistory history(makeTransform("run_history_order.csv"));
    const TransformResultPtr first = makeResult("first");
    const TransformResultPtr second = makeResult("second");

    history.addResult(first);
    history.addResult(second);

    REQUIRE(2 == history.results().size());
    REQUIRE(first == history.results()[0]);
    REQUIRE(second == history.results()[1]);
}

TEST_CASE("RunHistory - addResult stores a SingleRun result", "[RunHistory]") {
    const TransformPtr transform = makeTransform("run_history_single_run.csv");
    RunHistory history(transform);
    SingleRun run(transform);

    history.addResult(run.execute());

    REQUIRE(1 == history.results().size());
    REQUIRE(run.result() == history.results()[0]);
    REQUIRE(history.results()[0]->success);
}

TEST_CASE("RunHistory - not copyable or movable", "[RunHistory]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<RunHistory>);
    REQUIRE_FALSE(std::is_copy_assignable_v<RunHistory>);
    REQUIRE_FALSE(std::is_move_constructible_v<RunHistory>);
    REQUIRE_FALSE(std::is_move_assignable_v<RunHistory>);
}
