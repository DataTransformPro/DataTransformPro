#include "FormulaExpression.h"

namespace dtp {

FormulaExpression::FormulaExpression() {
}

void FormulaExpression::addToken(std::unique_ptr<FormulaToken> token) {
    if (token == nullptr) {
        return;
    }
    _tokens.push_back(std::move(token));
}

void FormulaExpression::clear() {
    _tokens.clear();
}

const std::vector<std::unique_ptr<FormulaToken>>& FormulaExpression::tokens() const {
    return _tokens;
}
}  // namespace dtp