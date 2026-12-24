#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <variant>
#include <vector>

#include "model/LoadException.h"
#include "model/dataframe/CsvWriter.h"
#include "model/transform/Pipeline.h"

#include "../../helper/PreferenceHelper.h"
#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

FieldSpecPtr makeVariable(const Id& id, const std::string& name, ColumnType type = unknownColumn) {
    return std::make_shared<FieldSpec>(id, name, type);
}

DataFrameSpecPtr makeFrame(const Id& id, const std::string& name) {
    return std::make_shared<DataFrameSpec>(id, name);
}

// spec with the fields of data/small.csv
DataFrameSpecPtr makeSmallCsvSpec(const Id& id) {
    const DataFrameSpecPtr spec = makeFrame(id, "small");
    spec->appendField(makeVariable("f1", "name", characterColumn));
    spec->appendField(makeVariable("f2", "age", integerColumn));
    spec->appendField(makeVariable("f3", "value", realColumn));
    return spec;
}

}  // namespace

TEST_CASE("Pipeline - not copyable or movable", "[Pipeline]") {
    REQUIRE_FALSE(std::is_copy_constructible_v<Pipeline>);
    REQUIRE_FALSE(std::is_copy_assignable_v<Pipeline>);
    REQUIRE_FALSE(std::is_move_constructible_v<Pipeline>);
    REQUIRE_FALSE(std::is_move_assignable_v<Pipeline>);
}

TEST_CASE("Pipeline - lookups in empty pipeline return null", "[Pipeline]") {
    const Pipeline pipeline(nullptr);

    REQUIRE(pipeline.variable("v1") == nullptr);
    REQUIRE(pipeline.variableByName("total") == nullptr);
    REQUIRE(pipeline.dataframe("d1") == nullptr);
    REQUIRE(pipeline.dataframeByName("sales") == nullptr);
}

TEST_CASE("Pipeline - find variable by id and name", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr total = makeVariable("v1", "total");
    const FieldSpecPtr count = makeVariable("v2", "count");
    pipeline.addVariable(total);
    pipeline.addVariable(count);

    REQUIRE(pipeline.variable("v1") == total);
    REQUIRE(pipeline.variable("v2") == count);
    REQUIRE(pipeline.variableByName("total") == total);
    REQUIRE(pipeline.variableByName("count") == count);
    // an id is not a name, and a name is not an id
    REQUIRE(pipeline.variable("total") == nullptr);
    REQUIRE(pipeline.variableByName("v1") == nullptr);
    REQUIRE(pipeline.variableByName("Total") == nullptr);
}

TEST_CASE("Pipeline - find dataframe by id and name", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFrameSpecPtr sales = makeFrame("d1", "sales");
    const DataFrameSpecPtr stock = makeFrame("d2", "stock");
    pipeline.addDataframe(sales);
    pipeline.addDataframe(stock);

    REQUIRE(pipeline.dataframe("d1") == sales);
    REQUIRE(pipeline.dataframe("d2") == stock);
    REQUIRE(pipeline.dataframeByName("sales") == sales);
    REQUIRE(pipeline.dataframeByName("stock") == stock);
    REQUIRE(pipeline.dataframe("sales") == nullptr);
    REQUIRE(pipeline.dataframeByName("d1") == nullptr);
    REQUIRE(pipeline.dataframeByName("Sales") == nullptr);
}

TEST_CASE("Pipeline - variables and dataframes are separate", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr variable = makeVariable("x", "same");
    const DataFrameSpecPtr frame = makeFrame("x", "same");
    pipeline.addVariable(variable);
    pipeline.addDataframe(frame);

    pipeline.removeVariable("x");

    REQUIRE(pipeline.variable("x") == nullptr);
    REQUIRE(pipeline.dataframe("x") == frame);
    REQUIRE(pipeline.dataframeByName("same") == frame);
}

TEST_CASE("Pipeline - add ignores null", "[Pipeline]") {
    Pipeline pipeline(nullptr);

    REQUIRE_FALSE(pipeline.addVariable(nullptr));
    REQUIRE_FALSE(pipeline.addDataframe(nullptr));
    // a stored null would crash a lookup by name
    REQUIRE(pipeline.variableByName("total") == nullptr);
    REQUIRE(pipeline.dataframeByName("sales") == nullptr);
}

TEST_CASE("Pipeline - adding the same id replaces the spec", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr variable = makeVariable("v1", "new");
    const DataFrameSpecPtr frame = makeFrame("d1", "new");
    pipeline.addVariable(makeVariable("v1", "old"));
    pipeline.addDataframe(makeFrame("d1", "old"));

    REQUIRE(pipeline.addVariable(variable));
    REQUIRE(pipeline.addDataframe(frame));

    REQUIRE(pipeline.variable("v1") == variable);
    REQUIRE(pipeline.variableByName("old") == nullptr);
    REQUIRE(pipeline.dataframe("d1") == frame);
    REQUIRE(pipeline.dataframeByName("old") == nullptr);
}

TEST_CASE("Pipeline - add rejects a duplicate variable name", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr total = makeVariable("v1", "total");
    const FieldSpecPtr count = makeVariable("v2", "count");
    REQUIRE(pipeline.addVariable(total));
    REQUIRE(pipeline.addVariable(count));

    REQUIRE_FALSE(pipeline.addVariable(makeVariable("v3", "total")));
    // a replacement must not take the name of a different variable
    REQUIRE_FALSE(pipeline.addVariable(makeVariable("v2", "total")));

    REQUIRE(pipeline.variable("v3") == nullptr);
    REQUIRE(pipeline.variable("v2") == count);
    REQUIRE(pipeline.variableByName("total") == total);
}

TEST_CASE("Pipeline - add rejects a duplicate dataframe name", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFrameSpecPtr sales = makeFrame("d1", "sales");
    const DataFrameSpecPtr stock = makeFrame("d2", "stock");
    REQUIRE(pipeline.addDataframe(sales));
    REQUIRE(pipeline.addDataframe(stock));

    REQUIRE_FALSE(pipeline.addDataframe(makeFrame("d3", "sales")));
    REQUIRE_FALSE(pipeline.addDataframe(makeFrame("d2", "sales")));

    REQUIRE(pipeline.dataframe("d3") == nullptr);
    REQUIRE(pipeline.dataframe("d2") == stock);
    REQUIRE(pipeline.dataframeByName("sales") == sales);
}

TEST_CASE("Pipeline - same id and name replaces the spec", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr variable = makeVariable("v1", "total");
    const DataFrameSpecPtr frame = makeFrame("d1", "sales");
    REQUIRE(pipeline.addVariable(makeVariable("v1", "total")));
    REQUIRE(pipeline.addDataframe(makeFrame("d1", "sales")));

    REQUIRE(pipeline.addVariable(variable));
    REQUIRE(pipeline.addDataframe(frame));

    REQUIRE(pipeline.variable("v1") == variable);
    REQUIRE(pipeline.dataframe("d1") == frame);
}

TEST_CASE("Pipeline - a removed name can be used again", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    REQUIRE(pipeline.addVariable(makeVariable("v1", "total")));
    REQUIRE(pipeline.addDataframe(makeFrame("d1", "sales")));

    pipeline.removeVariable("v1");
    pipeline.removeDataframe("d1");

    REQUIRE(pipeline.addVariable(makeVariable("v2", "total")));
    REQUIRE(pipeline.addDataframe(makeFrame("d2", "sales")));
}

TEST_CASE("Pipeline - remove erases only the given id", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total"));
    pipeline.addVariable(makeVariable("v2", "count"));
    pipeline.addDataframe(makeFrame("d1", "sales"));
    pipeline.addDataframe(makeFrame("d2", "stock"));

    pipeline.removeVariable("v1");
    pipeline.removeDataframe("d1");
    pipeline.removeVariable("unknown");
    pipeline.removeDataframe("unknown");

    REQUIRE(pipeline.variable("v1") == nullptr);
    REQUIRE(pipeline.variable("v2") != nullptr);
    REQUIRE(pipeline.dataframe("d1") == nullptr);
    REQUIRE(pipeline.dataframe("d2") != nullptr);
}

TEST_CASE("Pipeline - clear methods", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total"));
    pipeline.addDataframe(makeFrame("d1", "sales"));

    SECTION("clearVariables keeps dataframes") {
        pipeline.deleteVariables();
        REQUIRE(pipeline.variable("v1") == nullptr);
        REQUIRE(pipeline.dataframe("d1") != nullptr);
    }
    SECTION("clearDataframes keeps variables") {
        pipeline.deleteDataframes();
        REQUIRE(pipeline.variable("v1") != nullptr);
        REQUIRE(pipeline.dataframe("d1") == nullptr);
    }
    SECTION("clear removes both") {
        pipeline.clear();
        REQUIRE(pipeline.variable("v1") == nullptr);
        REQUIRE(pipeline.dataframe("d1") == nullptr);
    }
}

TEST_CASE("Pipeline - new variable has no value", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total", integerColumn));

    REQUIRE(pipeline.value("v1") != nullptr);
    REQUIRE(*pipeline.value("v1") == VariableValue{});
}

TEST_CASE("Pipeline - value of unknown variable", "[Pipeline]") {
    Pipeline pipeline(nullptr);

    REQUIRE_FALSE(pipeline.setValue("v1", int64{1}));
    REQUIRE(pipeline.value("v1") == nullptr);
}

TEST_CASE("Pipeline - setValue accepts only the variable type", "[Pipeline]") {
    struct Case {
        ColumnType type;
        bool acceptsBool;
        bool acceptsInteger;
        bool acceptsReal;
        bool acceptsText;
    };
    // realColumn accepts an integer, but stores it as double
    const Case cases[] = {
        {booleanColumn, true, false, false, false},  {integerColumn, false, true, false, false},
        {realColumn, false, true, true, false},      {numericColumn, false, true, true, false},
        {categoryColumn, false, false, false, true}, {characterColumn, false, false, false, true},
        {dateColumn, false, false, false, true},     {unknownColumn, true, true, true, true},
        {mixedColumn, true, true, true, true},       {NAColumn, false, false, false, false},
    };

    for (const Case& c : cases) {
        CAPTURE(static_cast<int>(c.type));
        Pipeline pipeline(nullptr);
        pipeline.addVariable(makeVariable("v1", "x", c.type));

        CHECK(c.acceptsBool == pipeline.setValue("v1", true));
        CHECK(c.acceptsInteger == pipeline.setValue("v1", int64{7}));
        CHECK(c.acceptsReal == pipeline.setValue("v1", 1.5));
        CHECK(c.acceptsText == pipeline.setValue("v1", std::string("abc")));
        CHECK(pipeline.setValue("v1", std::monostate{}));
        CHECK(*pipeline.value("v1") == VariableValue{});
    }
}

TEST_CASE("Pipeline - setValue stores and overwrites the value", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total", integerColumn));
    pipeline.addVariable(makeVariable("v2", "label", characterColumn));

    REQUIRE(pipeline.setValue("v1", int64{1}));
    REQUIRE(pipeline.setValue("v2", "abc"));
    const VariableValue* total = pipeline.value("v1");
    REQUIRE(pipeline.setValue("v1", int64{2}));

    REQUIRE(*total == VariableValue{int64{2}});
    REQUIRE(*pipeline.value("v2") == VariableValue{std::string("abc")});
}

TEST_CASE("Pipeline - real variable stores integer as double", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "price", realColumn));
    pipeline.addVariable(makeVariable("v2", "any", numericColumn));

    REQUIRE(pipeline.setValue("v1", int64{3}));
    REQUIRE(pipeline.setValue("v2", int64{3}));

    REQUIRE(*pipeline.value("v1") == VariableValue{3.0});
    REQUIRE(*pipeline.value("v2") == VariableValue{int64{3}});
}

TEST_CASE("Pipeline - rejected value keeps the current value", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total", integerColumn));
    REQUIRE(pipeline.setValue("v1", int64{5}));

    REQUIRE_FALSE(pipeline.setValue("v1", "abc"));

    REQUIRE(*pipeline.value("v1") == VariableValue{int64{5}});
}

TEST_CASE("Pipeline - value goes when its variable goes", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addVariable(makeVariable("v1", "total", integerColumn));
    REQUIRE(pipeline.setValue("v1", int64{5}));

    SECTION("replace clears the value") {
        REQUIRE(pipeline.addVariable(makeVariable("v1", "total", characterColumn)));
        REQUIRE(*pipeline.value("v1") == VariableValue{});
    }
    SECTION("rejected add keeps the value") {
        REQUIRE_FALSE(pipeline.addVariable(makeVariable("v2", "total", integerColumn)));
        REQUIRE(*pipeline.value("v1") == VariableValue{int64{5}});
    }
    SECTION("remove") {
        pipeline.removeVariable("v1");
        REQUIRE(pipeline.value("v1") == nullptr);
    }
    SECTION("clear") {
        pipeline.clear();
        REQUIRE(pipeline.value("v1") == nullptr);
    }
}

TEST_CASE("Pipeline - new dataframe has no value", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addDataframe(makeSmallCsvSpec("d1"));

    REQUIRE(pipeline.dataframeValue("d1") == nullptr);
}

TEST_CASE("Pipeline - set, read and clear dataframe value", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFramePtr frame = loadSmallCsv();
    pipeline.addDataframe(makeSmallCsvSpec("d1"));

    REQUIRE(pipeline.setDataframeValue("d1", frame));
    REQUIRE(pipeline.dataframeValue("d1") == frame);
    REQUIRE(3 == pipeline.dataframeValue("d1")->rowCount());

    REQUIRE(pipeline.setDataframeValue("d1", nullptr));
    REQUIRE(pipeline.dataframeValue("d1") == nullptr);
    REQUIRE(pipeline.dataframe("d1") != nullptr);
}

TEST_CASE("Pipeline - dataframe matches spec made from it", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFramePtr frame = loadSmallCsv();
    const DataFrameSpecPtr spec = std::make_shared<DataFrameSpec>(makeDataFrameSpec(frame));
    pipeline.addDataframe(spec);

    REQUIRE(pipeline.setDataframeValue(spec->id(), frame));
    // the key is the spec id, not the dataframe id
    REQUIRE_FALSE(pipeline.setDataframeValue(frame->id(), frame));
    REQUIRE(pipeline.dataframeValue(frame->id()) == nullptr);
}

TEST_CASE("Pipeline - setDataframeValue rejects bad values", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFramePtr frame = loadSmallCsv();
    const DataFrameSpecPtr spec = makeSmallCsvSpec("d1");
    pipeline.addDataframe(spec);
    REQUIRE(pipeline.setDataframeValue("d1", frame));

    SECTION("unknown id") {
        REQUIRE_FALSE(pipeline.setDataframeValue("d2", frame));
    }
    SECTION("dataframe not loaded") {
        REQUIRE_FALSE(pipeline.setDataframeValue("d1", std::make_shared<DataFrame>("small", stripQuotesPref())));
    }
    SECTION("missing column") {
        spec->appendField(makeVariable("f4", "extra", characterColumn));
        REQUIRE_FALSE(pipeline.setDataframeValue("d1", loadSmallCsv()));
    }
    SECTION("different column order") {
        const FieldSpecPtr first = spec->getField(0u);
        spec->removeField(0u);
        spec->appendField(first);
        REQUIRE_FALSE(pipeline.setDataframeValue("d1", loadSmallCsv()));
    }
    REQUIRE(pipeline.dataframeValue("d1") == frame);
}

TEST_CASE("Pipeline - dataframe value goes with its dataframe", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    pipeline.addDataframe(makeSmallCsvSpec("d1"));
    REQUIRE(pipeline.setDataframeValue("d1", loadSmallCsv()));

    SECTION("replace clears the value") {
        REQUIRE(pipeline.addDataframe(makeSmallCsvSpec("d1")));
    }
    SECTION("remove") {
        pipeline.removeDataframe("d1");
    }
    SECTION("clear") {
        pipeline.clear();
    }
    REQUIRE(pipeline.dataframeValue("d1") == nullptr);
}

TEST_CASE("Pipeline - new pipeline lists nothing", "[Pipeline]") {
    const Pipeline pipeline(nullptr);

    REQUIRE(pipeline.variables().empty());
    REQUIRE(pipeline.dataframes().empty());
}

TEST_CASE("Pipeline - variables lists specs and values", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const FieldSpecPtr total = makeVariable("v1", "total", integerColumn);
    const FieldSpecPtr label = makeVariable("v2", "label", characterColumn);
    pipeline.addVariable(total);
    pipeline.addVariable(label);
    REQUIRE(pipeline.setValue("v1", int64{5}));

    REQUIRE(2 == pipeline.variables().size());
    REQUIRE(pipeline.variables().at("v1").spec == total);
    REQUIRE(pipeline.variables().at("v1").value == VariableValue{int64{5}});
    REQUIRE(pipeline.variables().at("v2").spec == label);
    REQUIRE(pipeline.variables().at("v2").value == VariableValue{});
    REQUIRE(pipeline.dataframes().empty());

    pipeline.removeVariable("v1");
    REQUIRE(1 == pipeline.variables().size());
    REQUIRE_FALSE(pipeline.variables().contains("v1"));
}

TEST_CASE("Pipeline - dataframes lists specs and values", "[Pipeline]") {
    Pipeline pipeline(nullptr);
    const DataFramePtr frame = loadSmallCsv();
    const DataFrameSpecPtr small = makeSmallCsvSpec("d1");
    const DataFrameSpecPtr stock = makeFrame("d2", "stock");
    pipeline.addDataframe(small);
    pipeline.addDataframe(stock);
    REQUIRE(pipeline.setDataframeValue("d1", frame));

    REQUIRE(2 == pipeline.dataframes().size());
    REQUIRE(pipeline.dataframes().at("d1").spec == small);
    REQUIRE(pipeline.dataframes().at("d1").value == frame);
    REQUIRE(pipeline.dataframes().at("d2").spec == stock);
    REQUIRE(pipeline.dataframes().at("d2").value == nullptr);
    REQUIRE(pipeline.variables().empty());

    pipeline.removeDataframe("d1");
    REQUIRE(1 == pipeline.dataframes().size());
    REQUIRE_FALSE(pipeline.dataframes().contains("d1"));
}

namespace {

// a new runtime directory in temp/, removed when it goes out of scope
struct RuntimeDirectory {
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "temp" / generateId("rt");
    ExecutionStatePtr state = std::make_shared<ExecutionState>(path);

    ~RuntimeDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(path, ec);
    }
};

}  // namespace

TEST_CASE("Pipeline - createRuntime writes a CSV but does not load it", "[Pipeline]") {
    const RuntimeDirectory runtime;
    runtime.state->createSingleRuntimeDirectory("run1");
    Pipeline pipeline(stripQuotesPref());
    REQUIRE(pipeline.addDataframe(makeSmallCsvSpec("d1")));

    pipeline.createRuntime(runtime.state);

    const DataFramePtr df = pipeline.dataframeValue("d1");
    REQUIRE(df);
    REQUIRE_FALSE(df->isLoaded());  // Windows: the file must not be mapped while rows are added
    REQUIRE_FALSE(df->metadata()->isReady());
    REQUIRE("small" == df->name());
    REQUIRE(runtime.path / "run1" / "small.csv" == df->filePath());
    REQUIRE(std::filesystem::exists(df->filePath()));

    pipeline.loadRuntime();

    REQUIRE(df->isLoaded());
    REQUIRE(0 == df->rowCount());
    REQUIRE(std::vector<std::string>{"name", "age", "value"} == df->columnNames());
    REQUIRE(integerColumn == df->metadata()->columnType(1));
    REQUIRE(df->metadata()->isReady());
}

TEST_CASE("Pipeline - createRuntime keeps dots and commas in names", "[Pipeline]") {
    const RuntimeDirectory runtime;
    Pipeline pipeline(stripQuotesPref());
    const DataFrameSpecPtr spec = makeFrame("d1", "sales.2026");
    spec->appendField(makeVariable("f1", "last, first", characterColumn));
    spec->appendField(makeVariable("f2", "total", realColumn));
    REQUIRE(pipeline.addDataframe(spec));

    pipeline.createRuntime(runtime.state);
    pipeline.loadRuntime();

    const DataFramePtr df = pipeline.dataframeValue("d1");
    REQUIRE("sales.2026" == df->name());
    REQUIRE(spec->fieldNames() == df->columnNames());
}

TEST_CASE("Pipeline - createRuntime does not overwrite a file", "[Pipeline]") {
    const RuntimeDirectory runtime;
    Pipeline pipeline(stripQuotesPref());
    REQUIRE(pipeline.addDataframe(makeSmallCsvSpec("d1")));
    pipeline.createRuntime(runtime.state);
    const DataFramePtr first = pipeline.dataframeValue("d1");

    REQUIRE_THROWS_AS(pipeline.createRuntime(runtime.state), LoadException);

    REQUIRE(first == pipeline.dataframeValue("d1"));
}

TEST_CASE("Pipeline - createRuntime handles a frame with no fields", "[Pipeline]") {
    const RuntimeDirectory runtime;
    Pipeline pipeline(stripQuotesPref());
    REQUIRE(pipeline.addDataframe(makeFrame("d1", "empty")));

    pipeline.createRuntime(runtime.state);
    pipeline.loadRuntime();

    REQUIRE(pipeline.dataframeValue("d1")->isLoaded());
    REQUIRE(0 == pipeline.dataframeValue("d1")->rowCount());
}

TEST_CASE("Pipeline - createRuntime with null state", "[Pipeline]") {
    Pipeline pipeline(stripQuotesPref());
    REQUIRE_NOTHROW(pipeline.createRuntime(nullptr));  // no dataframes, so nothing to create

    REQUIRE(pipeline.addDataframe(makeFrame("d1", "sales")));
    REQUIRE_THROWS_AS(pipeline.createRuntime(nullptr), std::invalid_argument);
}

TEST_CASE("Pipeline - loadRuntime loads the rows written", "[Pipeline]") {
    const RuntimeDirectory runtime;
    Pipeline pipeline(stripQuotesPref());
    REQUIRE(pipeline.addDataframe(makeSmallCsvSpec("d1")));
    REQUIRE(pipeline.addDataframe(makeFrame("d2", "other")));
    REQUIRE_NOTHROW(pipeline.loadRuntime());  // no values yet, so nothing to load
    pipeline.createRuntime(runtime.state);
    const DataFramePtr df = pipeline.dataframeValue("d1");
    CsvWriter writer(df->filePath());
    writer.writeRow(std::vector<std::string>{"serge", "58", "45.2"});
    writer.writeRow(std::vector<std::string>{"kathy", "57", "11"});
    writer.close();

    pipeline.loadRuntime();

    REQUIRE(2 == df->rowCount());
    REQUIRE("kathy" == df->at(0, 1));
    REQUIRE(df->metadata()->isReady());
    REQUIRE(pipeline.dataframeValue("d2")->isLoaded());
}
