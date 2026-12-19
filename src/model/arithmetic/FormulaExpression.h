#ifndef DTP_FORMULAEXPRESSION_H
#define DTP_FORMULAEXPRESSION_H
#include "FormulaToken.h"

#include <functional>
#include <optional>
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

    // value of the field a FieldToken names, or std::nullopt if it has none (a missing value).
    // throws if the field has a value that is not a number
    using FieldValue = std::function<std::optional<double>(const Id&)>;

    /**
     * @return std::nullopt if fieldValue gives std::nullopt for a field; the remaining fields are not read
     * @throws std::invalid_argument if the expression is malformed; exceptions from fieldValue pass through
     */
    std::optional<double> evaluate(const FieldValue& fieldValue) const;

    FormulaExpression(const FormulaExpression&) = default;

    FormulaExpression(FormulaExpression&&) = default;

    FormulaExpression& operator=(const FormulaExpression&) = default;

    FormulaExpression& operator=(FormulaExpression&&) = default;
};

}  // namespace dtp

#endif
