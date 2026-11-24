#include "FormulaExpression.h"

#include <type_traits>

namespace dtp {

// = default is silently deleted if a member blocks it, so check the variant nesting keeps all four
static_assert(std::is_copy_constructible_v<FormulaExpression> && std::is_copy_assignable_v<FormulaExpression>);
static_assert(std::is_move_constructible_v<FormulaExpression> && std::is_move_assignable_v<FormulaExpression>);
static_assert(std::is_copy_constructible_v<FormulaToken> && std::is_move_constructible_v<FormulaToken>);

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
}  // namespace dtp
