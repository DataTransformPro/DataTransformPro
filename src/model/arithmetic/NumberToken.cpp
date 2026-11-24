#include "NumberToken.h"

namespace dtp {

NumberToken::NumberToken(double value): _value(value) {
}

double NumberToken::value() const {
    return _value;
}
}  // namespace dtp