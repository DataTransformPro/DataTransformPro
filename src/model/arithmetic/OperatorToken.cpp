#include "OperatorToken.h"

namespace dtp {

OperatorToken::OperatorToken(Operator op) :_operator(op) {
}

Operator OperatorToken::op() const {
    return _operator;
}

}  // namespace dtp