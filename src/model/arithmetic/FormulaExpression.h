#ifndef DTP_FORMULAEXPRESSION_H
#define DTP_FORMULAEXPRESSION_H
#include "FormulaToken.h"

#include <memory>
#include <vector>

namespace dtp {

/**
 * single expression of form - expression|token+. surrounded by brackets
 */
class FormulaExpression : public FormulaToken {
    // tokens are owned by pointer: FormulaToken is polymorphic and cannot be copied
    std::vector<std::unique_ptr<FormulaToken>> _tokens;

   public:
    FormulaExpression();

    ~FormulaExpression() override = default;

    void addToken(std::unique_ptr<FormulaToken> token);

    void clear();

    // tokens in the order they were added
    const std::vector<std::unique_ptr<FormulaToken>>& tokens() const;

    FormulaExpression(const FormulaExpression&) = delete;

    FormulaExpression(FormulaExpression&&) = delete;

    FormulaExpression& operator=(const FormulaExpression&) = delete;

    FormulaExpression& operator=(FormulaExpression&&) = delete;
};

}  // namespace dtp

#endif
