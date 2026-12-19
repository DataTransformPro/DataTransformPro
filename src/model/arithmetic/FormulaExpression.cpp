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
constexpr int PRECEDENCE_POWER = 3;
int precedence(Operator op) {
    switch (op) {
        case Operator::plus:
        case Operator::minus: return 1;
        case Operator::multiply:
        case Operator::divide:
        case Operator::modulus: return 2;
        case Operator::power: return PRECEDENCE_POWER;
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

// one level of an expression, split into its parts. ops[k] sits between operands[k] and operands[k + 1]
struct Parts {
    Operator function = Operator::nil;         // leading sqrt/log2/log10, applied to the rest
    std::vector<const FormulaToken*> operands;  // NumberToken, FieldToken or FormulaExpression
    std::vector<bool> negated;                  // odd count of minus signs before operands[k]
    std::vector<Operator> ops;
};

// splits one level, without nested expressions. throws if it is not: operand (binary operator, operand)*
Parts split(const std::vector<FormulaToken>& tokens) {
    Parts parts;
    size_t t = 0;
    if (!tokens.empty()) {
        if (const auto* op = std::get_if<OperatorToken>(&tokens.front()); op != nullptr && isFunction(op->op())) {
            parts.function = op->op();
            t = 1;
        }
    }
    if (t >= tokens.size()) {
        throw std::invalid_argument("formula is empty");
    }
    bool expectOperand = true;
    bool negated = false;
    for (; t < tokens.size(); ++t) {
        const FormulaToken& token = tokens[t];
        if (const auto* op = std::get_if<OperatorToken>(&token)) {
            if (expectOperand && op->op() == Operator::minus) {
                negated = !negated;
                continue;
            }
            if (expectOperand) {
                throw std::invalid_argument(std::string("operand expected, found '") + operatorSymbol(op->op()) + "'");
            }
            if (precedence(op->op()) == 0) {
                throw std::invalid_argument(std::string("'") + operatorSymbol(op->op()) + "' is not a binary operator");
            }
            parts.ops.push_back(op->op());
            expectOperand = true;
            continue;
        }
        if (!expectOperand) {
            throw std::invalid_argument("operator expected between 2 operands");
        }
        parts.operands.push_back(&token);
        parts.negated.push_back(negated);
        negated = false;
        expectOperand = false;
    }
    if (expectOperand) {
        throw std::invalid_argument("operand expected after the last operator");
    }
    return parts;
}

// throws if expression, or an expression nested in it, is malformed
void validate(const FormulaExpression& expression) {
    for (const FormulaToken* operand : split(expression.tokens()).operands) {
        if (const auto* nested = std::get_if<FormulaExpression>(operand)) {
            validate(*nested);
        }
    }
}

// precedence climbing from values[i]. A minus sign binds looser than ^ but tighter than * / %:
// a negated operand is negated after the ^ chain to its right, so - 2 ^ 2 = -(2 ^ 2)
double climb(const Parts& parts, const std::vector<double>& values, size_t& i, int minPrecedence, bool skipNegation = false) {
    double lhs = values[i];
    if (parts.negated[i] && !skipNegation) {
        lhs = -climb(parts, values, i, PRECEDENCE_POWER, true);
    }
    while (i < parts.ops.size() && precedence(parts.ops[i]) >= minPrecedence) {
        const Operator op = parts.ops[i];
        const int next = op == Operator::power ? precedence(op) : precedence(op) + 1;  // power is right associative
        ++i;
        const double rhs = climb(parts, values, i, next);
        lhs = applyBinary(op, lhs, rhs);
    }
    return lhs;
}

// expression must be valid (see validate). std::nullopt as soon as a field has no value
std::optional<double> compute(const FormulaExpression& expression, const FormulaExpression::FieldValue& fieldValue) {
    const Parts parts = split(expression.tokens());
    std::vector<double> values;
    values.reserve(parts.operands.size());
    for (const FormulaToken* operand : parts.operands) {
        std::optional<double> value;
        if (const auto* number = std::get_if<NumberToken>(operand)) {
            value = number->value();
        } else if (const auto* field = std::get_if<FieldToken>(operand)) {
            value = fieldValue(field->id());
        } else if (const auto* nested = std::get_if<FormulaExpression>(operand)) {
            value = compute(*nested, fieldValue);
        }
        if (!value) {
            return std::nullopt;
        }
        values.push_back(*value);
    }
    size_t i = 0;
    const double result = climb(parts, values, i, 1);
    return parts.function == Operator::nil ? result : applyFunction(parts.function, result);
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

// cost: validate and compute each call split on every level, so each level is split twice per call (per row in
// MapStep::execute). Kept simple on purpose; if profiling shows a cost, split once and check before reading fields
std::optional<double> FormulaExpression::evaluate(const FieldValue& fieldValue) const {
    validate(*this);
    return compute(*this, fieldValue);
}
}  // namespace dtp
