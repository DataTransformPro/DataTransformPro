#ifndef DTP_OPERATORTOKEN_H
#define DTP_OPERATORTOKEN_H
#include "FormulaToken.h"
#include "Operator.h"

namespace dtp {
class OperatorToken : public FormulaToken {
    Operator _operator;

public:
    explicit OperatorToken(Operator op);

    ~OperatorToken() override = default;

    Operator op() const;

    OperatorToken(const OperatorToken&) = delete;

    OperatorToken(OperatorToken&&) = delete;

    OperatorToken& operator=(const OperatorToken&) = delete;

    OperatorToken& operator=(OperatorToken&&) = delete;
};
}  // namespace dtp
#endif
