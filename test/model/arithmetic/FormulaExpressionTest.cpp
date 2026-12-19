#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "model/arithmetic/FormulaExpression.h"

using namespace dtp;

namespace {

const OperatorToken PLUS(Operator::plus);
const OperatorToken MINUS(Operator::minus);
const OperatorToken TIMES(Operator::multiply);
const OperatorToken DIVIDE(Operator::divide);
const OperatorToken MOD(Operator::modulus);
const OperatorToken POWER(Operator::power);

// expression from tokens; a FormulaExpression token nests (brackets or a function)
FormulaExpression formula(std::vector<FormulaToken> tokens) {
    FormulaExpression expression;
    for (FormulaToken& token : tokens) {
        expression.addToken(std::move(token));
    }
    return expression;
}

// function applied to operand, as AddFormulaWidget nests it: (op operand)
FormulaExpression apply(Operator op, FormulaToken operand) {
    return formula({OperatorToken(op), std::move(operand)});
}

// fields "a" = 2, "b" = 3, "c" = 4, and "m" has no value (missing). any other id throws
std::optional<double> fieldValue(const Id& id) {
    if (id == "m") {
        return std::nullopt;
    }
    static const std::map<Id, double> values{{"a", 2.0}, {"b", 3.0}, {"c", 4.0}};
    const auto it = values.find(id);
    if (it == values.end()) {
        throw std::out_of_range("no field " + id);
    }
    return it->second;
}

// value of expression, which must have one
double eval(const FormulaExpression& expression) {
    const std::optional<double> value = expression.evaluate(fieldValue);
    REQUIRE(value.has_value());
    return *value;
}

}  // namespace

TEST_CASE("FormulaExpression - evaluate single operand", "[FormulaExpression]") {
    REQUIRE(1.5 == eval(formula({NumberToken(1.5)})));
    REQUIRE(2.0 == eval(formula({FieldToken("a")})));
}

TEST_CASE("FormulaExpression - evaluate each binary operator", "[FormulaExpression]") {
    REQUIRE(5.0 == eval(formula({FieldToken("a"), PLUS, FieldToken("b")})));
    REQUIRE(-1.0 == eval(formula({FieldToken("a"), MINUS, FieldToken("b")})));
    REQUIRE(6.0 == eval(formula({FieldToken("a"), TIMES, FieldToken("b")})));
    REQUIRE(0.5 == eval(formula({FieldToken("a"), DIVIDE, FieldToken("c")})));
    REQUIRE(3.0 == eval(formula({NumberToken(7), MOD, FieldToken("c")})));
    REQUIRE(8.0 == eval(formula({FieldToken("a"), POWER, FieldToken("b")})));
}

TEST_CASE("FormulaExpression - evaluate uses operator precedence", "[FormulaExpression]") {
    // 2 + 3 * 4 = 14, not 20
    REQUIRE(14.0 == eval(formula({FieldToken("a"), PLUS, FieldToken("b"), TIMES, FieldToken("c")})));
    // 1 + 2 ^ 3 / 4 = 3
    REQUIRE(3.0 == eval(formula({NumberToken(1), PLUS, FieldToken("a"), POWER, FieldToken("b"), DIVIDE, FieldToken("c")})));
    // 10 - 2 * 3 % 4 = 8: * and % are equal, left to right
    REQUIRE(8.0 == eval(formula({NumberToken(10), MINUS, FieldToken("a"), TIMES, FieldToken("b"), MOD, FieldToken("c")})));
}

TEST_CASE("FormulaExpression - evaluate associativity", "[FormulaExpression]") {
    // 10 - 4 - 3 = 3 and 24 / 4 / 2 = 3: left associative
    REQUIRE(3.0 == eval(formula({NumberToken(10), MINUS, NumberToken(4), MINUS, NumberToken(3)})));
    REQUIRE(3.0 == eval(formula({NumberToken(24), DIVIDE, NumberToken(4), DIVIDE, NumberToken(2)})));
    // 2 ^ 3 ^ 2 = 2 ^ 9 = 512: right associative
    REQUIRE(512.0 == eval(formula({FieldToken("a"), POWER, FieldToken("b"), POWER, NumberToken(2)})));
}

TEST_CASE("FormulaExpression - evaluate brackets", "[FormulaExpression]") {
    // (2 + 3) * 4 = 20
    REQUIRE(20.0 == eval(formula({formula({FieldToken("a"), PLUS, FieldToken("b")}), TIMES, FieldToken("c")})));
    // ((2)) = 2
    REQUIRE(2.0 == eval(formula({formula({FieldToken("a")})})));
}

TEST_CASE("FormulaExpression - evaluate functions", "[FormulaExpression]") {
    REQUIRE(2.0 == eval(formula({apply(Operator::sqrt, FieldToken("c"))})));
    REQUIRE(3.0 == eval(formula({apply(Operator::log2, NumberToken(8))})));
    REQUIRE(3.0 == eval(formula({apply(Operator::log10, NumberToken(1000))})));
    // sqrt(log2(16)) = 2, innermost first
    REQUIRE(2.0 == eval(formula({apply(Operator::sqrt, apply(Operator::log2, NumberToken(16)))})));
    // a function binds to its operand only: sqrt(4) + 1 = 3
    REQUIRE(3.0 == eval(formula({apply(Operator::sqrt, FieldToken("c")), PLUS, NumberToken(1)})));
    // a top level function applies to the rest: sqrt (2 + 2) = 2
    REQUIRE(2.0 == eval(formula({OperatorToken(Operator::sqrt), FieldToken("a"), PLUS, FieldToken("a")})));
}

TEST_CASE("FormulaExpression - evaluate follows std:: for bad domain", "[FormulaExpression]") {
    REQUIRE(std::isinf(eval(formula({FieldToken("a"), DIVIDE, NumberToken(0)}))));
    REQUIRE(std::isnan(eval(formula({NumberToken(0), DIVIDE, NumberToken(0)}))));
    REQUIRE(std::isnan(eval(formula({NumberToken(1), MOD, NumberToken(0)}))));
    REQUIRE(std::isnan(eval(formula({apply(Operator::sqrt, NumberToken(-1))}))));
    REQUIRE(-INFINITY == eval(formula({apply(Operator::log2, NumberToken(0))})));
}

TEST_CASE("FormulaExpression - evaluate malformed throws", "[FormulaExpression]") {
    // empty, at top level and nested
    REQUIRE_THROWS_AS(eval(FormulaExpression()), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), PLUS, FormulaExpression()})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({OperatorToken(Operator::sqrt)})), std::invalid_argument);
    // binary operator at the start, operator at the end, 2 operands or 2 binary operators in a row
    REQUIRE_THROWS_AS(eval(formula({PLUS, FieldToken("a")})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), PLUS})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), MINUS})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), PLUS, MINUS})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({MINUS})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), NumberToken(1)})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), TIMES, PLUS, NumberToken(1)})), std::invalid_argument);
    // not binary operators
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), OperatorToken(Operator::equals), NumberToken(1)})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), OperatorToken(Operator::nil), NumberToken(1)})), std::invalid_argument);
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), OperatorToken(Operator::sqrt), NumberToken(1)})), std::invalid_argument);
}

TEST_CASE("FormulaExpression - evaluate passes fieldValue errors", "[FormulaExpression]") {
    REQUIRE_THROWS_AS(eval(formula({FieldToken("a"), PLUS, FieldToken("unknown")})), std::out_of_range);
    REQUIRE_THROWS_AS(eval(formula({formula({FieldToken("unknown")})})), std::out_of_range);
}

TEST_CASE("FormulaExpression - evaluate reads each field token", "[FormulaExpression]") {
    std::vector<Id> read;
    const FormulaExpression expression = formula({FieldToken("a"), PLUS, formula({FieldToken("b"), TIMES, FieldToken("a")})});

    const std::optional<double> value = expression.evaluate([&read](const Id& id) {
        read.push_back(id);
        return fieldValue(id);
    });

    REQUIRE(8.0 == value);
    REQUIRE(std::vector<Id>{"a", "b", "a"} == read);
}

TEST_CASE("FormulaExpression - evaluate minus sign", "[FormulaExpression]") {
    REQUIRE(-2.0 == eval(formula({MINUS, FieldToken("a")})));
    // a minus sign after a binary operator: 3 - -2 = 5, 3 * -2 = -6
    REQUIRE(5.0 == eval(formula({FieldToken("b"), MINUS, MINUS, FieldToken("a")})));
    REQUIRE(-6.0 == eval(formula({FieldToken("b"), TIMES, MINUS, FieldToken("a")})));
    // 2 minus signs cancel: - - 2 = 2
    REQUIRE(2.0 == eval(formula({MINUS, MINUS, FieldToken("a")})));
    // before a bracket and a function: -(2 + 3) = -5, -sqrt(4) = -2
    REQUIRE(-5.0 == eval(formula({MINUS, formula({FieldToken("a"), PLUS, FieldToken("b")})})));
    REQUIRE(-2.0 == eval(formula({MINUS, apply(Operator::sqrt, FieldToken("c"))})));
    // inside a function: sqrt(- -4) = 2
    REQUIRE(2.0 == eval(formula({apply(Operator::sqrt, formula({MINUS, MINUS, FieldToken("c")}))})));
}

TEST_CASE("FormulaExpression - minus sign binds looser than power", "[FormulaExpression]") {
    // - 2 ^ 2 = -(2 ^ 2) = -4, not 4
    REQUIRE(-4.0 == eval(formula({MINUS, FieldToken("a"), POWER, NumberToken(2)})));
    // - 2 ^ 3 ^ 2 = -(2 ^ 9) = -512
    REQUIRE(-512.0 == eval(formula({MINUS, FieldToken("a"), POWER, FieldToken("b"), POWER, NumberToken(2)})));
    // 2 ^ - 1 = 0.5, and 2 ^ - 1 ^ 2 = 2 ^ -(1 ^ 2) = 0.5
    REQUIRE(0.5 == eval(formula({FieldToken("a"), POWER, MINUS, NumberToken(1)})));
    REQUIRE(0.5 == eval(formula({FieldToken("a"), POWER, MINUS, NumberToken(1), POWER, NumberToken(2)})));
    // but tighter than * and +: - 2 * 3 + 4 = -2, 4 - - 2 ^ 2 = 8
    REQUIRE(-2.0 == eval(formula({MINUS, FieldToken("a"), TIMES, FieldToken("b"), PLUS, FieldToken("c")})));
    REQUIRE(8.0 == eval(formula({FieldToken("c"), MINUS, MINUS, FieldToken("a"), POWER, NumberToken(2)})));
}

TEST_CASE("FormulaExpression - evaluate missing value gives nullopt", "[FormulaExpression]") {
    REQUIRE_FALSE(formula({FieldToken("m")}).evaluate(fieldValue));
    REQUIRE_FALSE(formula({FieldToken("a"), PLUS, FieldToken("m")}).evaluate(fieldValue));
    REQUIRE_FALSE(formula({MINUS, apply(Operator::sqrt, formula({FieldToken("m")}))}).evaluate(fieldValue));
}

TEST_CASE("FormulaExpression - missing value stops reading fields", "[FormulaExpression]") {
    std::vector<Id> read;
    const FormulaExpression expression = formula({FieldToken("a"), PLUS, FieldToken("m"), PLUS, FieldToken("b")});

    const std::optional<double> value = expression.evaluate([&read](const Id& id) {
        read.push_back(id);
        return fieldValue(id);
    });

    REQUIRE_FALSE(value);
    REQUIRE(std::vector<Id>{"a", "m"} == read);
}

TEST_CASE("FormulaExpression - missing value does not hide malformed", "[FormulaExpression]") {
    // the missing field comes first, the error is later and nested
    const FormulaExpression expression = formula({FieldToken("m"), PLUS, formula({FieldToken("a"), PLUS})});
    REQUIRE_THROWS_AS(expression.evaluate(fieldValue), std::invalid_argument);
}
