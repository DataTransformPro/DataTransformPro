#ifndef DTP_OPERATORTOKEN_H
#define DTP_OPERATORTOKEN_H
#include "Operator.h"

namespace dtp {
class OperatorToken {
    Operator _operator;

public:
    explicit OperatorToken(Operator op);

    ~OperatorToken() = default;

    Operator op() const;

    OperatorToken(const OperatorToken&) = default;

    OperatorToken(OperatorToken&&) = default;

    OperatorToken& operator=(const OperatorToken&) = default;

    OperatorToken& operator=(OperatorToken&&) = default;
};
}  // namespace dtp
#endif
