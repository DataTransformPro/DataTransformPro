#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "model/transform/CellFunction.h"
#include "model/transform/FunctionStep.h"

using namespace dtp;

TEST_CASE("CellFunction - unary string functions assign directly", "[CellFunction]") {
    const CellFunction trimFunction = trim;
    const CellFunction upper = uppercase;
    const CellFunction cap = capitalize;

    REQUIRE("a b" == trimFunction("  a b  "));
    REQUIRE("ABC" == upper("abc"));
    REQUIRE("Abc" == cap("abc"));
}

TEST_CASE("CellFunction - string factories bind arguments", "[CellFunction]") {
    REQUIRE("abcdef" == makeConcatenate("def")("abc"));
    REQUIRE("1000" == makeStripChar(",")("1,000"));
    REQUIRE("cat cat" == makeReplace("dog", "cat", false)("Dog dog"));
    REQUIRE("cat dog" == makeReplace("Dog", "cat", true, false)("Dog dog"));
    REQUIRE("bcd" == makeSubstring(1, 4)("abcdef"));
    REQUIRE("file.csv" == makeAppend(".csv")("file"));
    REQUIRE("pre_file" == makePrepend("pre_")("file"));
}

TEST_CASE("CellFunction - toCellFunction finds function by name", "[CellFunction]") {
    REQUIRE("Abc" == toCellFunction("capitalize").value()("abc"));
    REQUIRE("true" == toCellFunction("isEmpty").value()(""));
    REQUIRE("3" == toCellFunction("length").value()("abc"));
    REQUIRE("abc" == toCellFunction("lowercase").value()("ABC"));
    REQUIRE("a b" == toCellFunction("trim").value()("  a b  "));
    REQUIRE("  a b" == toCellFunction("trimEnd").value()("  a b  "));
    REQUIRE("a b  " == toCellFunction("trimStart").value()("  a b  "));
    REQUIRE("ABC" == toCellFunction("uppercase").value()("abc"));
}

TEST_CASE("CellFunction - toCellFunction unknown name is nullopt", "[CellFunction]") {
    REQUIRE_FALSE(toCellFunction("Unknown").has_value());
    REQUIRE_FALSE(toCellFunction("").has_value());
    REQUIRE_FALSE(toCellFunction("Uppercase").has_value());  // names are case-sensitive
}

TEST_CASE("CellFunction - factory keeps its own copy of arguments", "[CellFunction]") {
    CellFunction function;
    {
        std::string suffix = ".csv";
        function = makeAppend(suffix);
        suffix = "changed";
    }
    REQUIRE("file.csv" == function("file"));
}

TEST_CASE("CellFunction - string functions with non-string result", "[CellFunction]") {
    REQUIRE("5" == makeLength()("hello"));
    REQUIRE("0" == makeLength()(""));
    REQUIRE("true" == makeIsEmpty()(""));
    REQUIRE("false" == makeIsEmpty()(" "));
}

TEST_CASE("CellFunction - string conversions normalise", "[CellFunction]") {
    REQUIRE("42" == makeToInteger()("+42"));
    REQUIRE("1.5" == makeToReal()("1.50"));
    REQUIRE("true" == makeToBool()("Yes"));
    REQUIRE("false" == makeToBool()("n"));
    REQUIRE_THROWS_AS(makeToInteger()("abc"), std::invalid_argument);
    REQUIRE_THROWS_AS(makeToBool()("maybe"), std::invalid_argument);
}

TEST_CASE("CellFunction - numeric factories", "[CellFunction]") {
    REQUIRE("6" == makeIncrement<int>()("5"));
    REQUIRE("4" == makeDecrement<int>()("5"));
    REQUIRE("2.5" == makeIncrement<double>()("1.5"));
    REQUIRE("15" == makeAdd<std::int64_t>(10)("5"));
    REQUIRE("-5" == makeSubtract<std::int64_t>(10)("5"));
    REQUIRE("4" == makeAdd(2.5)("1.5"));
    REQUIRE("3" == makeSquareRoot<int>()("10"));
    REQUIRE("1.5" == makeSquareRoot<double>()("2.25"));
    REQUIRE("1.5" == makeToString<double>()("+1.50"));
    REQUIRE("true" == makeToBool<int>()("1"));
    REQUIRE("false" == makeToBool<double>()("0.0"));
}

TEST_CASE("CellFunction - numeric factory errors propagate", "[CellFunction]") {
    REQUIRE_THROWS_AS(makeIncrement<int>()("abc"), std::invalid_argument);
    REQUIRE_THROWS_AS(makeIncrement<int>()("2147483647"), std::overflow_error);
    REQUIRE_THROWS_AS(makeDecrement<unsigned>()("0"), std::underflow_error);
    REQUIRE_THROWS_AS(makeAdd<int>(1)("99999999999"), std::out_of_range);
    REQUIRE_THROWS_AS(makeSquareRoot<int>()("-4"), std::domain_error);
    REQUIRE_THROWS_AS(makeToBool<int>()("2"), std::domain_error);
}

TEST_CASE("CellFunction - FunctionItem holds a function", "[CellFunction]") {
    const FunctionItem item{{0, 1}, "append", makeAppend("_x")};

    REQUIRE(0u == item.fields.first);
    REQUIRE(1u == item.fields.second);
    REQUIRE("append" == item.name);
    REQUIRE("a_x" == item.function("a"));

    REQUIRE(std::is_copy_constructible_v<FunctionItem>);
    REQUIRE(std::is_move_constructible_v<FunctionItem>);
    REQUIRE(std::is_copy_assignable_v<FunctionItem>);
    REQUIRE(std::is_move_assignable_v<FunctionItem>);
}
