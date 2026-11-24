#ifndef DTP_FORMULAEXPRESSION_H
#define DTP_FORMULAEXPRESSION_H
#include "FormulaToken.h"

#include <vector>

namespace dtp {

/**
 * single expression of form - expression|token+. surrounded by brackets
 */
class FormulaExpression {
    // std::vector allows the incomplete FormulaToken, which contains FormulaExpression itself
    std::vector<FormulaToken> _tokens;

   public:
    FormulaExpression();

    ~FormulaExpression() = default;

    void addToken(FormulaToken token);

    void clear();

    // tokens in the order they were added
    const std::vector<FormulaToken>& tokens() const;

    FormulaExpression(const FormulaExpression&) = default;

    FormulaExpression(FormulaExpression&&) = default;

    FormulaExpression& operator=(const FormulaExpression&) = default;

    FormulaExpression& operator=(FormulaExpression&&) = default;
};

}  // namespace dtp

#endif
