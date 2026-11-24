#include <catch2/catch_test_macros.hpp>
#include <variant>

#include "model/arithmetic/FormulaExpression.h"

using namespace dtp;

namespace {

// 2 + in.price
FormulaExpression twoPlusPrice() {
    FormulaExpression expression;
    expression.addToken(NumberToken(2.0));
    expression.addToken(OperatorToken(Operator::plus));
    expression.addToken(FieldToken("price"));
    return expression;
}

}  // namespace

TEST_CASE("FormulaToken - number token value", "[FormulaToken]") {
    const NumberToken token(2.5);
    REQUIRE(2.5 == token.value());

    const NumberToken copy = token;
    REQUIRE(2.5 == copy.value());
}

TEST_CASE("FormulaToken - field token id", "[FormulaToken]") {
    const FieldToken token("price");
    REQUIRE("price" == token.id());

    const FieldToken copy = token;
    REQUIRE("price" == copy.id());
}

TEST_CASE("FormulaToken - operator token op", "[FormulaToken]") {
    const OperatorToken token(Operator::divide);
    REQUIRE(Operator::divide == token.op());

    const OperatorToken copy = token;
    REQUIRE(Operator::divide == copy.op());
}

TEST_CASE("FormulaToken - variant holds the added token type", "[FormulaToken]") {
    const FormulaToken number = NumberToken(1.0);
    const FormulaToken field = FieldToken("price");
    const FormulaToken op = OperatorToken(Operator::minus);
    const FormulaToken expression = FormulaExpression();

    REQUIRE(std::holds_alternative<NumberToken>(number));
    REQUIRE(std::holds_alternative<FieldToken>(field));
    REQUIRE(std::holds_alternative<OperatorToken>(op));
    REQUIRE(std::holds_alternative<FormulaExpression>(expression));
}

TEST_CASE("FormulaExpression - new expression is empty", "[FormulaToken]") {
    const FormulaExpression expression;
    REQUIRE(expression.tokens().empty());
}

TEST_CASE("FormulaExpression - tokens keep the order they were added", "[FormulaToken]") {
    const FormulaExpression expression = twoPlusPrice();
    const auto& tokens = expression.tokens();

    REQUIRE(3 == tokens.size());
    REQUIRE(2.0 == std::get<NumberToken>(tokens[0]).value());
    REQUIRE(Operator::plus == std::get<OperatorToken>(tokens[1]).op());
    REQUIRE("price" == std::get<FieldToken>(tokens[2]).id());
}

TEST_CASE("FormulaExpression - clear removes all tokens", "[FormulaToken]") {
    FormulaExpression expression = twoPlusPrice();
    expression.clear();
    REQUIRE(expression.tokens().empty());

    // the expression can be used again after clear
    expression.addToken(NumberToken(7.0));
    REQUIRE(1 == expression.tokens().size());
}

TEST_CASE("FormulaExpression - nested expression is a token", "[FormulaToken]") {
    // 3 * (2 + in.price)
    FormulaExpression outer;
    outer.addToken(NumberToken(3.0));
    outer.addToken(OperatorToken(Operator::multiply));
    outer.addToken(twoPlusPrice());

    REQUIRE(3 == outer.tokens().size());
    const auto* inner = std::get_if<FormulaExpression>(&outer.tokens()[2]);
    REQUIRE(inner != nullptr);
    REQUIRE(3 == inner->tokens().size());
    REQUIRE("price" == std::get<FieldToken>(inner->tokens()[2]).id());
}

TEST_CASE("FormulaExpression - copy is independent of the original", "[FormulaToken]") {
    FormulaExpression inner = twoPlusPrice();
    FormulaExpression outer;
    outer.addToken(inner);

    // the nested token is a copy, so clearing the source does not change it
    inner.clear();
    REQUIRE(3 == std::get<FormulaExpression>(outer.tokens()[0]).tokens().size());

    // a copied expression keeps its nested tokens when the original is cleared
    const FormulaExpression copy = outer;
    outer.clear();
    REQUIRE(1 == copy.tokens().size());
    REQUIRE(3 == std::get<FormulaExpression>(copy.tokens()[0]).tokens().size());
}

TEST_CASE("FormulaExpression - move keeps the tokens", "[FormulaToken]") {
    FormulaExpression source = twoPlusPrice();
    const FormulaExpression moved = std::move(source);
    REQUIRE(3 == moved.tokens().size());

    FormulaExpression assigned;
    assigned = twoPlusPrice();
    REQUIRE(3 == assigned.tokens().size());
}
