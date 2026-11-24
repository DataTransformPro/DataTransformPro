#ifndef DTP_FORMULATOKEN_H
#define DTP_FORMULATOKEN_H
#include "FieldToken.h"
#include "NumberToken.h"
#include "OperatorToken.h"

#include <variant>

namespace dtp {

class FormulaExpression;

/**
 * one token of a formula. A FormulaExpression is a token too, so expressions can nest (brackets).
 * FormulaExpression is incomplete here: include FormulaExpression.h to create, copy or visit a token.
 */
using FormulaToken = std::variant<NumberToken, FieldToken, OperatorToken, FormulaExpression>;

}  // namespace dtp

#endif
