#ifndef DTP_NUMBERTOKEN_H
#define DTP_NUMBERTOKEN_H

#include "FormulaToken.h"

namespace dtp {

class NumberToken : public FormulaToken {
    double _value;

   public:
    explicit NumberToken(double value);

    ~NumberToken() override = default;

    double value() const;

    NumberToken(const NumberToken&) = delete;

    NumberToken(NumberToken&&) = delete;

    NumberToken& operator=(const NumberToken&) = delete;

    NumberToken& operator=(NumberToken&&) = delete;
};

}  // namespace dtp

#endif
