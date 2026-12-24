#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "model/arithmetic/FormulaExpression.h"
#include "model/transform/CellFunction.h"
#include "model/transform/MapStep.h"

#include "helper/LoadHelper.h"

using namespace dtp;

namespace {

using Positions = std::vector<size32>;

using Order = std::vector<std::string>;

// field ids of spec, in order
Order order(const DataFrameSpec& spec) {
    Order ids;
    for (const auto& field : spec.fields()) {
        ids.push_back(field->id());
    }
    return ids;
}

// field names of spec, in order
Order names(const DataFrameSpec& spec) {
    Order result;
    for (const auto& field : spec.fields()) {
        result.push_back(field->name());
    }
    return result;
}

// id the ctor gave the small.csv input column at col
Id inputId(const MapStep& step, size32 col) {
    return step.inputFields().fields()[col]->id();
}

// id the ctor gave the small.csv output column at col
Id outputId(const MapStep& step, size32 col) {
    return step.outputFields().fields()[col]->id();
}

// formula "field + 1", or "(field + 1)" when nested
FormulaExpression plusOne(const Id& field, bool nested = false) {
    FormulaExpression expression;
    expression.addToken(FieldToken(field));
    expression.addToken(OperatorToken(Operator::plus));
    expression.addToken(NumberToken(1));
    if (!nested) {
        return expression;
    }
    FormulaExpression outer;
    outer.addToken(std::move(expression));
    return outer;
}

}  // namespace

TEST_CASE("MapStep - new step has no mappings", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.mapping().empty());
    REQUIRE(step.mappingsFor(0).empty());
}

TEST_CASE("MapStep - basic mapping by id", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    const DataFrameSpec& in = step.inputFields();
    const DataFrameSpec& out = step.outputFields();
    step.map(in.getField(0)->id(), out.getField(1)->id());

    REQUIRE(Positions{1} == step.mappingsFor(0));
}

TEST_CASE("MapStep - basic mapping by index", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.map(2, 0);

    REQUIRE(Positions{0} == step.mappingsFor(2));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - map index out of bounds throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.map(3, 0), std::invalid_argument);
    REQUIRE_THROWS_AS(step.map(0, 3), std::invalid_argument);
    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - map same pair twice is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.map(0, 1));
    REQUIRE_FALSE(step.map(0, 1));
    REQUIRE_FALSE(step.map(inputId(step, 0), outputId(step, 1)));

    REQUIRE(Positions{1} == step.mappingsFor(0));
}

TEST_CASE("MapStep - map output from second input is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(inputId(step, 0), outputId(step, 0));

    REQUIRE_FALSE(step.map(inputId(step, 1), outputId(step, 0)));
    REQUIRE_FALSE(step.map(1, 0));
    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(step.mappingsFor(1).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove mapping frees output for remap", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    step.removeMapping(0, 0);
    step.map(1, 0);

    REQUIRE(step.mappingsFor(0).empty());
    REQUIRE(Positions{0} == step.mappingsFor(1));
}

TEST_CASE("MapStep - remove mapping keeps other outputs", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(0, 1);
    step.map(0, 2);

    step.removeMapping(0, 1);

    REQUIRE(Positions{0, 2} == step.mappingsFor(0));
    REQUIRE(2 == step.mapping().size());
}

TEST_CASE("MapStep - remove last mapping keeps fields", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    step.removeMapping(0, 0);

    REQUIRE(step.mapping().empty());
    REQUIRE(3 == step.inputSize());
    REQUIRE(3 == step.outputSize());
}

TEST_CASE("MapStep - remove unknown mapping is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    step.removeMapping(1, 0);
    step.removeMapping(0, 1);
    step.removeMapping(99, 99);

    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - map unknown field throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id nameId = inputId(step, 0);
    const Id outId = outputId(step, 0);

    REQUIRE_THROWS_AS(step.map("missing", outId), std::out_of_range);
    REQUIRE_THROWS_AS(step.map(nameId, "missing"), std::out_of_range);
    REQUIRE_THROWS_AS(step.map(outId, nameId), std::out_of_range);
    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - remove input field removes its mappings", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(1, 1);

    step.removeInputField(inputId(step, 0));

    // input 1 shifts down to 0
    REQUIRE(Positions{1} == step.mappingsFor(0));
    REQUIRE(step.mappingsFor(1).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove input field shifts later inputs", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(2, 2);

    step.removeInputField(inputId(step, 1));

    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(Positions{2} == step.mappingsFor(1));
    REQUIRE(step.mappingsFor(2).empty());
}

TEST_CASE("MapStep - remove output field removes its mappings", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(0, 1);
    step.map(1, 2);
    const Id out2 = outputId(step, 1);
    const Id out3 = outputId(step, 2);

    step.removeOutputField(out2);
    step.removeOutputField(out3);

    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(step.mappingsFor(1).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - remove output field shifts later outputs", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(1, 2);

    step.removeOutputField(outputId(step, 1));

    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(Positions{1} == step.mappingsFor(1));
}

TEST_CASE("MapStep - remove unknown field keeps mappings", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    step.removeInputField("missing");
    step.removeOutputField("missing");

    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - clear fields removes all mappings", "[MapStep]") {
    MapStep inputCleared("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    inputCleared.map(0, 0);
    inputCleared.clearInputFields();
    REQUIRE(inputCleared.mapping().empty());

    MapStep outputCleared("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    outputCleared.map(0, 0);
    outputCleared.clearOutputFields();
    REQUIRE(outputCleared.mapping().empty());
}

TEST_CASE("MapStep - remove via InOutStep removes mappings", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.map(1, 1);

    InOutStep& base = step;
    base.removeInputField(inputId(step, 0));
    base.removeOutputField(outputId(step, 1));

    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - execute copies mapped values", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(2, 0);
    step.map(0, 1);
    step.map(0, 2);
    std::vector<std::string_view> input{"a", "b", "c"};
    std::vector<std::string> output;

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"c", "a", "a"} == output);
}

TEST_CASE("MapStep - execute leaves unmapped outputs empty", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(1, 1);
    std::vector<std::string_view> input{"a", "b", "c"};
    std::vector<std::string> output{"old-1", "old-2", "old-3", "old-4"};

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"", "b", ""} == output);
}

TEST_CASE("MapStep - execute fails on short input row", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(2, 0);
    std::vector<std::string_view> input{"a"};
    std::vector<std::string> output;

    const TransformResultPtr result = step.execute(nullptr, input, output);

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE_FALSE(result->message.empty());
    REQUIRE(step.name() == result->stepName);
}

TEST_CASE("MapStep - mapping lists pairs in mapped order", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(2, 0);
    step.mapTransform(0, makeAppend("!"), 1);

    const std::vector<SingleTransform>& mapping = step.mapping();

    REQUIRE(2 == mapping.size());
    REQUIRE(2 == mapping[0].inputPos);
    REQUIRE(0 == mapping[0].outputPos);
    REQUIRE_FALSE(mapping[0].function.has_value());
    REQUIRE(0 == mapping[1].inputPos);
    REQUIRE(1 == mapping[1].outputPos);
    REQUIRE(mapping[1].function.has_value());
}

TEST_CASE("MapStep - mapTransform stores function name and args", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapTransform(0, makeSubstring(1, 3), 1, "substring", SubstringArgs{.start = 1, .end = 3});
    step.mapTransform(1, makeAppend("!"), 0);

    const std::vector<SingleTransform>& mapping = step.mapping();

    REQUIRE(2 == mapping.size());
    REQUIRE("substring" == mapping[0].functionName);
    const auto* args = std::get_if<SubstringArgs>(&mapping[0].functionArgs);
    REQUIRE(args != nullptr);
    REQUIRE(1 == args->start);
    REQUIRE(3 == args->end);
    REQUIRE(mapping[1].functionName.empty());
    REQUIRE(std::holds_alternative<std::monostate>(mapping[1].functionArgs));
}

TEST_CASE("MapStep - mapTransform index out of bounds throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.mapTransform(3, makeAppend("!"), 0), std::invalid_argument);
    REQUIRE_THROWS_AS(step.mapTransform(0, makeAppend("!"), 3), std::invalid_argument);
    REQUIRE(step.mapping().empty());
}

TEST_CASE("MapStep - mapTransform output from second input is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    REQUIRE_FALSE(step.mapTransform(1, makeAppend("!"), 0));
    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(step.mappingsFor(1).empty());
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - map output already transformed is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapTransform(0, makeAppend("!"), 0);

    REQUIRE_FALSE(step.map(1, 0));
    REQUIRE(Positions{0} == step.mappingsFor(0));
    REQUIRE(1 == step.mapping().size());
}

TEST_CASE("MapStep - mapTransform same pair keeps first function", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    REQUIRE(step.mapTransform(0, makeAppend("!"), 0));
    REQUIRE_FALSE(step.mapTransform(0, makeAppend("?"), 0));
    std::vector<std::string_view> input{"a", "b", "c"};
    std::vector<std::string> output;

    REQUIRE(1 == step.mapping().size());
    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"a!", "", ""} == output);
}

TEST_CASE("MapStep - execute applies transform functions", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapTransform(0, makeAppend("!"), 0);
    step.mapTransform(0, makePrepend(">"), 1);
    step.map(2, 2);
    std::vector<std::string_view> input{"a", "b", "c"};
    std::vector<std::string> output;

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"a!", ">a", "c"} == output);
}

TEST_CASE("MapStep - execute fails when a transform throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapTransform(0, makeToInteger(), 0);
    std::vector<std::string_view> input{"abc", "b", "c"};
    std::vector<std::string> output;

    const TransformResultPtr result = step.execute(nullptr, input, output);

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE_FALSE(result->message.empty());
}

TEST_CASE("MapStep - remove input field keeps transform", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.mapTransform(1, makeAppend("!"), 1);

    step.removeInputField(inputId(step, 0));
    std::vector<std::string_view> input{"b", "c"};
    std::vector<std::string> output;

    REQUIRE(Positions{1} == step.mappingsFor(0));
    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"", "b!", ""} == output);
}

TEST_CASE("MapStep - is an InOutStep, not copyable/movable", "[MapStep]") {
    REQUIRE(std::is_base_of_v<TransformStep, MapStep>);
    REQUIRE(std::is_base_of_v<FunctionStep, MapStep>);
    REQUIRE(std::is_base_of_v<InOutStep, MapStep>);
    REQUIRE(std::has_virtual_destructor_v<TransformStep>);
    REQUIRE_FALSE(std::is_copy_constructible_v<MapStep>);
    REQUIRE_FALSE(std::is_copy_assignable_v<MapStep>);
    REQUIRE_FALSE(std::is_move_constructible_v<MapStep>);
    REQUIRE_FALSE(std::is_move_assignable_v<MapStep>);
}

TEST_CASE("MapStep - execute joins concat inputs in order", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    REQUIRE(step.mapConcat({2, 0, 2}, 1));
    step.map(0, 0);
    std::vector<std::string_view> input{"a", "b", "c"};
    std::vector<std::string> output{"old-1", "old-2", "old-3"};

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"a", "cac", ""} == output);
    REQUIRE(1 == step.concatMapping().size());
    REQUIRE(step.mappingsFor(2).empty());
}

TEST_CASE("MapStep - mapConcat empty or mapped output is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);

    REQUIRE_FALSE(step.mapConcat({}, 1));
    REQUIRE_FALSE(step.mapConcat({1, 2}, 0));
    REQUIRE(step.mapConcat({1, 2}, 1));
    REQUIRE_FALSE(step.mapConcat({0, 2}, 1));
    REQUIRE_FALSE(step.map(0, 1));
    REQUIRE(1 == step.concatMapping().size());
}

TEST_CASE("MapStep - mapConcat index out of bounds throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.mapConcat({0, 3}, 1), std::invalid_argument);
    REQUIRE_THROWS_AS(step.mapConcat({0, 1}, 3), std::invalid_argument);
    REQUIRE(step.concatMapping().empty());
}

TEST_CASE("MapStep - execute fails on short row for concat", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapConcat({0, 2}, 0);
    std::vector<std::string_view> input{"a"};
    std::vector<std::string> output;

    const TransformResultPtr result = step.execute(nullptr, input, output);

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE_FALSE(result->message.empty());
}

TEST_CASE("MapStep - remove input field removes concat using it", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapConcat({0, 1}, 0);
    step.mapConcat({2, 2}, 1);

    step.removeInputField(inputId(step, 1));

    REQUIRE(1 == step.concatMapping().size());
    REQUIRE(Positions{1, 1} == step.concatMapping()[0].inputPos);
    REQUIRE(1 == step.concatMapping()[0].outputPos);
}

TEST_CASE("MapStep - remove output field shifts concat output", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapConcat({0, 1}, 0);
    step.mapConcat({1, 2}, 2);

    step.removeOutputField(outputId(step, 0));

    REQUIRE(1 == step.concatMapping().size());
    REQUIRE(Positions{1, 2} == step.concatMapping()[0].inputPos);
    REQUIRE(1 == step.concatMapping()[0].outputPos);
}

TEST_CASE("MapStep - clear removes concat mappings", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapConcat({0, 1}, 0);
    step.map(2, 1);

    step.clear();

    REQUIRE(step.mapping().empty());
    REQUIRE(step.concatMapping().empty());
    REQUIRE(step.mapConcat({0, 1}, 0));
}

TEST_CASE("MapStep - execute puts concat separator between values", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    REQUIRE(step.mapConcat({0, 1, 2}, 0, ", "));
    REQUIRE(step.mapConcat({2}, 1, "-"));
    std::vector<std::string_view> input{"a", "", "c"};
    std::vector<std::string> output;

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"a, , c", "c", ""} == output);
    REQUIRE(", " == step.concatMapping()[0].separator);
}

TEST_CASE("MapStep - mapFormula stores formula for output", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.mapFormula(plusOne(inputId(step, 0)), 2));

    REQUIRE(1 == step.formulaMapping().size());
    REQUIRE(2 == step.formulaMapping()[0].outputPos);
    REQUIRE(3 == step.formulaMapping()[0].expression.tokens().size());
}

TEST_CASE("MapStep - mapFormula empty or mapped output is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.mapConcat({1, 2}, 1);

    REQUIRE_FALSE(step.mapFormula(FormulaExpression(), 2));
    REQUIRE_FALSE(step.mapFormula(plusOne(inputId(step, 0)), 0));
    REQUIRE_FALSE(step.mapFormula(plusOne(inputId(step, 0)), 1));
    REQUIRE(step.mapFormula(plusOne(inputId(step, 0)), 2));
    REQUIRE_FALSE(step.mapFormula(plusOne(inputId(step, 1)), 2));
    REQUIRE_FALSE(step.map(1, 2));
    REQUIRE_FALSE(step.mapConcat({0, 1}, 2));
    REQUIRE(1 == step.formulaMapping().size());
}

TEST_CASE("MapStep - mapFormula output out of bounds throws", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.mapFormula(plusOne(inputId(step, 0)), 3), std::invalid_argument);
    REQUIRE(step.formulaMapping().empty());
}

TEST_CASE("MapStep - remove input field removes formula using it", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapFormula(plusOne(inputId(step, 0)), 0);
    step.mapFormula(plusOne(inputId(step, 1), true), 1);
    step.mapFormula(plusOne(inputId(step, 2)), 2);

    step.removeInputField(inputId(step, 1));

    REQUIRE(2 == step.formulaMapping().size());
    REQUIRE(0 == step.formulaMapping()[0].outputPos);
    REQUIRE(2 == step.formulaMapping()[1].outputPos);
}

TEST_CASE("MapStep - remove output field shifts formula outputs", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapFormula(plusOne(inputId(step, 0)), 1);
    step.mapFormula(plusOne(inputId(step, 0)), 2);

    step.removeOutputField(outputId(step, 1));

    REQUIRE(1 == step.formulaMapping().size());
    REQUIRE(1 == step.formulaMapping()[0].outputPos);
}

TEST_CASE("MapStep - clear removes formulas", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapFormula(plusOne(inputId(step, 0)), 0);

    step.clear();

    REQUIRE(step.formulaMapping().empty());
}

TEST_CASE("MapStep - execute formula adds field and constant", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(1, 1);
    step.mapFormula(plusOne(inputId(step, 0)), 2);
    std::vector<std::string_view> input{"1.5", "b", "c"};
    std::vector<std::string> output;

    REQUIRE(nullptr == step.execute(nullptr, input, output));
    REQUIRE(std::vector<std::string>{"", "b", "2.5"} == output);
}

TEST_CASE("MapStep - execute formula fails on non-numeric input", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapFormula(plusOne(inputId(step, 0)), 0);
    std::vector<std::string_view> input{"abc", "2", "3"};
    std::vector<std::string> output;

    const TransformResultPtr result = step.execute(nullptr, input, output);

    REQUIRE(result);
    REQUIRE_FALSE(result->success);
    REQUIRE(step.id() == result->stepId);
    REQUIRE(result->message.find("abc") != std::string::npos);
}

TEST_CASE("MapStep - execute formula leaves output empty if NA", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(1, 1);
    step.mapFormula(plusOne(inputId(step, 0)), 2);
    std::vector<std::string> output;

    // empty and NA (any case) are missing values: the formula output is empty, the row does not fail
    for (const std::string_view missing : {"", "NA", "na"}) {
        std::vector<std::string_view> input{missing, "b", "c"};
        REQUIRE(nullptr == step.execute(nullptr, input, output));
        REQUIRE(std::vector<std::string>{"", "b", ""} == output);
    }
}

TEST_CASE("MapStep - execute formula fails on short input row", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.mapFormula(plusOne(inputId(step, 2)), 0);
    std::vector<std::string_view> input{"1"};
    std::vector<std::string> output;

    REQUIRE(step.execute(nullptr, input, output));
}

TEST_CASE("MapStep - removeOutputMappings frees only that output", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.map(0, 0);
    step.mapConcat({1, 2}, 1);
    step.mapFormula(plusOne(inputId(step, 0)), 2);

    step.removeOutputMappings(1);
    REQUIRE(1 == step.mapping().size());
    REQUIRE(step.concatMapping().empty());
    REQUIRE(1 == step.formulaMapping().size());

    step.removeOutputMappings(0);
    step.removeOutputMappings(2);
    REQUIRE(step.mapping().empty());
    REQUIRE(step.formulaMapping().empty());

    // the outputs are free again, and an unmapped output is a no-op
    step.removeOutputMappings(0);
    REQUIRE(step.map(2, 0));
    REQUIRE(step.mapConcat({0, 1}, 1));
    REQUIRE(step.mapFormula(plusOne(inputId(step, 1)), 2));
}

TEST_CASE("MapStep - isOutputMapped for each mapping kind", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    REQUIRE_FALSE(step.isOutputMapped(0));

    step.map(0, 0);
    step.mapConcat({1, 2}, 1);
    step.mapFormula(plusOne(inputId(step, 0)), 2);
    REQUIRE(step.isOutputMapped(0));
    REQUIRE(step.isOutputMapped(1));
    REQUIRE(step.isOutputMapped(2));

    step.removeOutputMappings(1);
    REQUIRE_FALSE(step.isOutputMapped(1));
    REQUIRE_THROWS_AS(step.isOutputMapped(3), std::invalid_argument);
}

// TransformStep, FunctionStep and InOutStep are abstract: their behaviour is tested through MapStep

TEST_CASE("MapStep - each step has its own id", "[MapStep]") {
    const MapStep first("first", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const MapStep second("second", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(first.id() != second.id());
}

TEST_CASE("MapStep - new step copies dataframe columns", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.id().starts_with("st-"));
    REQUIRE("map" == step.name());
    REQUIRE(3 == step.inputSize());
    REQUIRE(3 == step.outputSize());
    REQUIRE("small" == step.inputFields().name());
    REQUIRE("small" == step.outputFields().name());
    REQUIRE(Order{"name", "age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "age", "value"} == names(step.outputFields()));
}

TEST_CASE("MapStep - new step copies dataframe column types", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    for (const DataFrameSpec* spec : {&step.inputFields(), &step.outputFields()}) {
        const auto& fields = spec->fields();
        REQUIRE(characterColumn == fields[0]->type());
        REQUIRE(integerColumn == fields[1]->type());
        REQUIRE(realColumn == fields[2]->type());
    }
}

TEST_CASE("MapStep - copied fields get unique ids", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    Order ids = order(step.inputFields());
    const Order outputIds = order(step.outputFields());
    ids.insert(ids.end(), outputIds.begin(), outputIds.end());
    std::ranges::sort(ids);

    REQUIRE(std::ranges::adjacent_find(ids) == ids.end());
}

TEST_CASE("MapStep - null pipeline throws", "[MapStep]") {
    REQUIRE_THROWS_AS(MapStep("map", nullptr, makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv())), std::invalid_argument);
}

TEST_CASE("MapStep - null input dataframe throws", "[MapStep]") {
    REQUIRE_THROWS_AS(MapStep("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(nullptr), makeDataFrameSpec(loadSmallCsv())), std::invalid_argument);
}

TEST_CASE("MapStep - null output dataframe throws", "[MapStep]") {
    REQUIRE_THROWS_AS(MapStep("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(nullptr)), std::invalid_argument);
}

TEST_CASE("MapStep - add field appends after dataframe columns", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.addOutputField(std::make_shared<FieldSpec>("out-1", "extra", integerColumn));

    REQUIRE(3 == step.inputSize());
    REQUIRE(4 == step.outputSize());
    REQUIRE(Order{"name", "age", "value", "extra"} == names(step.outputFields()));
}

TEST_CASE("MapStep - remove input and output fields by id", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.removeInputField(inputId(step, 0));
    step.removeOutputField(outputId(step, 1));

    REQUIRE(Order{"age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "value"} == names(step.outputFields()));
}

TEST_CASE("MapStep - remove field with unknown id is no-op", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.removeInputField(outputId(step, 0));  // output id, not in input
    step.removeOutputField("missing");

    REQUIRE(Order{"name", "age", "value"} == names(step.inputFields()));
    REQUIRE(Order{"name", "age", "value"} == names(step.outputFields()));
}

TEST_CASE("MapStep - clear input and output separately", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    step.clearInputFields();

    REQUIRE(0 == step.inputSize());
    REQUIRE(3 == step.outputSize());

    step.clearOutputFields();

    REQUIRE(0 == step.outputSize());
}

TEST_CASE("MapStep - fields keep insertion order", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    step.clearOutputFields();
    step.addOutputField(std::make_shared<FieldSpec>("c", "c", integerColumn));
    step.addOutputField(std::make_shared<FieldSpec>("a", "a", integerColumn));
    step.addOutputField(std::make_shared<FieldSpec>("b", "b", integerColumn));

    REQUIRE(Order{"c", "a", "b"} == order(step.outputFields()));
    REQUIRE("a" == step.outputFields().fields()[1]->name());
    REQUIRE(integerColumn == step.outputFields().fields()[1]->type());
}

TEST_CASE("MapStep - field by index", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE("age" == step.inputField(1)->name());
    REQUIRE(integerColumn == step.inputField(1)->type());
    REQUIRE("value" == step.outputField(2)->name());
    REQUIRE(step.inputField(0)->id() != step.outputField(0)->id());
}

TEST_CASE("MapStep - field by bad index throws", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.inputField(3), std::out_of_range);
    REQUIRE_THROWS_AS(step.outputField(3), std::out_of_range);
}

TEST_CASE("MapStep - field by name", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(inputId(step, 2) == step.inputField("value")->id());
    REQUIRE(outputId(step, 0) == step.outputField("name")->id());
}

TEST_CASE("MapStep - field by unknown name throws", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE_THROWS_AS(step.inputField("missing"), std::out_of_range);
    REQUIRE_THROWS_AS(step.outputField("missing"), std::out_of_range);
}

TEST_CASE("MapStep - field by duplicate name returns first", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id ageId = outputId(step, 1);
    step.addOutputField(std::make_shared<FieldSpec>("out-1", "age", realColumn));

    REQUIRE(ageId == step.outputField("age")->id());
}

TEST_CASE("MapStep - fields by name returns all matches in order", "[MapStep]") {
    MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));
    const Id ageId = outputId(step, 1);
    step.addOutputField(std::make_shared<FieldSpec>("out-1", "age", realColumn));

    const std::vector<FieldSpecPtr> matches = step.outputFields("age");

    REQUIRE(2 == matches.size());
    REQUIRE(ageId == matches[0]->id());
    REQUIRE("out-1" == matches[1]->id());
    REQUIRE(1 == step.inputFields("age").size());
}

TEST_CASE("MapStep - fields by unknown name is empty", "[MapStep]") {
    const MapStep step("map", std::make_shared<Pipeline>(nullptr), makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv()));

    REQUIRE(step.inputFields("missing").empty());
    REQUIRE(step.outputFields("missing").empty());
}
