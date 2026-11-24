#ifndef DTP_NUMBERTOKEN_H
#define DTP_NUMBERTOKEN_H


namespace dtp {

class NumberToken {
    double _value;

   public:
    explicit NumberToken(double value);

    ~NumberToken() = default;

    double value() const;

    NumberToken(const NumberToken&) = default;

    NumberToken(NumberToken&&) = default;

    NumberToken& operator=(const NumberToken&) = default;

    NumberToken& operator=(NumberToken&&) = default;
};

}  // namespace dtp

#endif
