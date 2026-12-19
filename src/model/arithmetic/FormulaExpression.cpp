#include "FormulaExpression.h"

#include <cmath>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace dtp {

// = default is silently deleted if a member blocks it, so check the variant nesting keeps all four
static_assert(std::is_copy_constructible_v<FormulaExpression> && std::is_copy_assignable_v<FormulaExpression>);
static_assert(std::is_move_constructible_v<FormulaExpression> && std::is_move_assignable_v<FormulaExpression>);
static_assert(std::is_copy_constructible_v<FormulaToken> && std::is_move_constructible_v<FormulaToken>);

namespace {

bool isFunction(Operator op) {
    return op == Operator::sqrt || op == Operator::log2 || op == Operator::log10;
}

// binary operator precedence, higher binds tighter. 0: not a binary operator
int precedence(Operator op) {
    switch (op) {
        case Operator::plus:
        case Operator::minus: return 1;
        case Operator::multiply:
        case Operator::divide:
        case Operator::modulus: return 2;
        case Operator::power: return 3;
        default: return 0;
    }
}

double applyBinary(Operator op, double lhs, double rhs) {
    switch (op) {
        case Operator::plus: return lhs + rhs;
        case Operator::minus: return lhs - rhs;
        case Operator::multiply: return lhs * rhs;
        case Operator::divide: return lhs / rhs;
        case Operator::modulus: return std::fmod(lhs, rhs);
        case Operator::power: return std::pow(lhs, rhs);
        default: throw std::invalid_argument(std::string("'") + operatorSymbol(op) + "' is not a binary operator");
    }
}

double applyFunction(Operator op, double value) {
    switch (op) {
        case Operator::sqrt: return std::sqrt(value);
        case Operator::log2: return std::log2(value);
        case Operator::log10: return std::log10(value);
        default: throw std::invalid_argument(std::string("'") + operatorSymbol(op) + "' is not a function");
    }
}

// precedence climbing over operands[i..] and ops[i..]; ops[k] sits between operands[k] and operands[k + 1]
double climb(const std::vector<double>& operands, const std::vector<Operator>& ops, size_t& i, int minPrecedence) {
    double lhs = operands[i];
    while (i < ops.size() && precedence(ops[i]) >= minPrecedence) {
        const Operator op = ops[i];
        const int next = op == Operator::power ? precedence(op) : precedence(op) + 1;  // power is right associative
        ++i;
        const double rhs = climb(operands, ops, i, next);
        lhs = applyBinary(op, lhs, rhs);
    }
    return lhs;
}

// tokens[first..] alternate operand, binary operator, operand... throws if they do not
double evaluateTokens(const std::vector<FormulaToken>& tokens, size_t first, const FormulaExpression::FieldValue& fieldValue) {
    if (first >= tokens.size()) {
        throw std::invalid_argument("formula is empty");
    }
    std::vector<double> operands;
    std::vector<Operator> ops;
    for (size_t t = first; t < tokens.size(); ++t) {
        const FormulaToken& token = tokens[t];
        const bool expectOperand = (t - first) % 2 == 0;
        if (const auto* op = std::get_if<OperatorToken>(&token)) {
            if (expectOperand) {
                throw std::invalid_argument(std::string("operand expected, found '") + operatorSymbol(op->op()) + "'");
            }
            if (precedence(op->op()) == 0) {
                throw std::invalid_argument(std::string("'") + operatorSymbol(op->op()) + "' is not a binary operator");
            }
            ops.push_back(op->op());
            continue;
        }
        if (!expectOperand) {
            throw std::invalid_argument("operator expected between 2 operands");
        }
        if (const auto* number = std::get_if<NumberToken>(&token)) {
            operands.push_back(number->value());
        } else if (const auto* field = std::get_if<FieldToken>(&token)) {
            operands.push_back(fieldValue(field->id()));
        } else if (const auto* nested = std::get_if<FormulaExpression>(&token)) {
            operands.push_back(nested->evaluate(fieldValue));
        }
    }
    if (operands.size() == ops.size()) {
        throw std::invalid_argument("operand expected after the last operator");
    }
    size_t i = 0;
    return climb(operands, ops, i, 1);
}

}  // namespace

FormulaExpression::FormulaExpression() {
}

void FormulaExpression::addToken(FormulaToken token) {
    _tokens.push_back(std::move(token));
}

void FormulaExpression::clear() {
    _tokens.clear();
}

const std::vector<FormulaToken>& FormulaExpression::tokens() const {
    return _tokens;
}

double FormulaExpression::evaluate(const FieldValue& fieldValue) const {
    if (!_tokens.empty()) {
        if (const auto* op = std::get_if<OperatorToken>(&_tokens.front()); op != nullptr && isFunction(op->op())) {
            return applyFunction(op->op(), evaluateTokens(_tokens, 1, fieldValue));
        }
    }
    return evaluateTokens(_tokens, 0, fieldValue);
}
}  // namespace dtp
