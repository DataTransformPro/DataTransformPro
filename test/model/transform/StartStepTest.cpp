#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "model/transform/StartStep.h"

#include "../../helper/PreferenceHelper.h"
#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

// a frame takes its name from the file, so load a copy of small.csv to get a different name
DataFramePtr loadSmallCsvAs(const std::string& name) {
    const std::filesystem::path root(REPO_DIR);
    const std::filesystem::path path = root / "temp" / (name + ".csv");
    std::filesystem::copy_file(root / "data" / "small.csv", path, std::filesystem::copy_options::overwrite_existing);
    DataFrameLoader loader(path, smallFileMetadata(), stripQuotesPref(), std::make_shared<InputConversion>());
    loader.spawn(NO_ID);
    waitForLoad(loader);
    REQUIRE_FALSE(loader.loadFailed());
    return loader.dataFrame();
}

}  // namespace

TEST_CASE("StartStep - constructor sets name", "[StartStep]") {
    const StartStep step("start");
    const StartStep unnamed("");

    REQUIRE("start" == step.name());
    REQUIRE(unnamed.name().empty());
}

TEST_CASE("StartStep - type is START", "[StartStep]") {
    REQUIRE(StepType::START == StartStep::type());
}

TEST_CASE("StartStep - no implicit conversion from string", "[StartStep]") {
    REQUIRE(std::is_constructible_v<StartStep, const std::string&>);
    REQUIRE_FALSE(std::is_convertible_v<const std::string&, StartStep>);
}

TEST_CASE("StartStep - not copyable or movable", "[StartStep]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<StartStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<StartStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<StartStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<StartStep>);
}

TEST_CASE("StartStep - new step has no inputs", "[StartStep]") {
    const StartStep step("start");

    REQUIRE(step.inputs().empty());
}

TEST_CASE("StartStep - addInput stores spec by dataframe id", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr frame = loadSmallCsv();

    step.addInput(frame);

    REQUIRE(1 == step.inputs().size());
    REQUIRE(step.inputs().contains(frame->id()));
    const DataFrameSpecPtr spec = step.inputs().at(frame->id());
    REQUIRE(spec != nullptr);
    REQUIRE(frame->name() == spec->name());
    REQUIRE(frame->columnCount() > 0);
    REQUIRE(frame->columnCount() == spec->size());
    for (size32 col = 0; col < spec->size(); ++col) {
        REQUIRE(frame->columnName(col) == spec->getField(col)->name());
        REQUIRE(frame->metadata()->columnType(col) == spec->getField(col)->type());
    }
}

TEST_CASE("StartStep - addInput stores each frame", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr first = loadSmallCsv();
    const DataFramePtr second = loadSmallCsvAs("start_step_other");

    REQUIRE(step.addInput(first));
    REQUIRE(step.addInput(second));

    REQUIRE(2 == step.inputs().size());
    REQUIRE(step.inputs().contains(first->id()));
    REQUIRE(step.inputs().contains(second->id()));
}

TEST_CASE("StartStep - addInput ignores null", "[StartStep]") {
    StartStep step("start");

    REQUIRE_FALSE(step.addInput(nullptr));

    REQUIRE(step.inputs().empty());
}

TEST_CASE("StartStep - addInput without metadata throws", "[StartStep]") {
    StartStep step("start");
    const auto frame = std::make_shared<DataFrame>("no metadata", standardPreferences());

    REQUIRE_THROWS_AS(step.addInput(frame), std::invalid_argument);
    REQUIRE(step.inputs().empty());
}

TEST_CASE("StartStep - addInput with unloaded frame throws", "[StartStep]") {
    StartStep step("start");
    const auto frame = std::make_shared<DataFrame>("not loaded", standardPreferences());
    frame->setMetadata(smallFileMetadata());

    REQUIRE_THROWS_AS(step.addInput(frame), std::invalid_argument);
    REQUIRE(step.inputs().empty());
}

TEST_CASE("StartStep - addInput same frame again replaces its spec", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr frame = loadSmallCsv();
    REQUIRE(step.addInput(frame));
    REQUIRE(integerColumn == step.inputById(frame->id())->getField(size32{1})->type());

    frame->metadata()->setColumnType(1, realColumn);
    REQUIRE(step.addInput(frame));

    REQUIRE(1 == step.inputs().size());
    REQUIRE(realColumn == step.inputById(frame->id())->getField(size32{1})->type());
}

TEST_CASE("StartStep - addInput rejects other frame with same name", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr first = loadSmallCsv();
    const DataFramePtr second = loadSmallCsv();
    REQUIRE(step.addInput(first));
    const DataFrameSpecPtr spec = step.inputById(first->id());

    REQUIRE_FALSE(step.addInput(second));

    REQUIRE(1 == step.inputs().size());
    REQUIRE(spec == step.inputById(first->id()));  // first input unchanged

    step.removeInput(first->id());
    REQUIRE(step.addInput(second));  // name is free again
}

TEST_CASE("StartStep - addInput does not keep the frame alive", "[StartStep]") {
    StartStep step("start");
    DataFramePtr frame = loadSmallCsv();
    const std::weak_ptr<DataFrame> observer = frame;

    step.addInput(frame);
    frame.reset();

    REQUIRE(observer.expired());
    REQUIRE(1 == step.inputs().size());
}

TEST_CASE("StartStep - removeInput removes only the given frame", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr first = loadSmallCsv();
    const DataFramePtr second = loadSmallCsvAs("start_step_other");
    step.addInput(first);
    step.addInput(second);

    step.removeInput(first->id());

    REQUIRE(1 == step.inputs().size());
    REQUIRE(step.inputs().contains(second->id()));
}

TEST_CASE("StartStep - removeInput with bad id is no-op", "[StartStep]") {
    StartStep step("start");
    step.addInput(loadSmallCsv());

    step.removeInput("");
    step.removeInput("missing");

    REQUIRE(1 == step.inputs().size());
}

TEST_CASE("StartStep - clearInputs", "[StartStep]") {
    StartStep step("start");
    step.clearInputs();  // no-op on empty step
    step.addInput(loadSmallCsv());
    step.addInput(loadSmallCsvAs("start_step_other"));
    REQUIRE(2 == step.inputs().size());

    step.clearInputs();

    REQUIRE(step.inputs().empty());
}

TEST_CASE("StartStep - inputByName finds the matching input", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr frame = loadSmallCsv();
    const DataFramePtr other = loadSmallCsvAs("start_step_other");
    step.addInput(frame);
    step.addInput(other);

    REQUIRE(step.inputs().at(frame->id()) == step.inputByName(frame->name()));
    REQUIRE(step.inputs().at(other->id()) == step.inputByName("start_step_other"));
}

TEST_CASE("StartStep - inputByName without a match returns null", "[StartStep]") {
    StartStep step("start");
    REQUIRE(nullptr == step.inputByName("missing"));  // no inputs

    step.addInput(loadSmallCsv());

    REQUIRE(nullptr == step.inputByName("missing"));
    REQUIRE(nullptr == step.inputByName(""));
}

TEST_CASE("StartStep - inputById finds the matching input", "[StartStep]") {
    StartStep step("start");
    const DataFramePtr first = loadSmallCsv();
    const DataFramePtr second = loadSmallCsvAs("start_step_other");
    step.addInput(first);
    step.addInput(second);

    REQUIRE(step.inputs().at(first->id()) == step.inputById(first->id()));
    REQUIRE(step.inputs().at(second->id()) == step.inputById(second->id()));
}

TEST_CASE("StartStep - inputById without a match returns null", "[StartStep]") {
    StartStep step("start");
    step.addInput(loadSmallCsv());

    REQUIRE(nullptr == step.inputById("missing"));
    REQUIRE(nullptr == step.inputById(""));
    REQUIRE(nullptr == step.inputById(NO_ID));
    REQUIRE(1 == step.inputs().size());  // lookup adds nothing
}
