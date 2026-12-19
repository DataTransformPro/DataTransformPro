#ifndef DTP_OPERATOR_H
#define DTP_OPERATOR_H

namespace dtp {
enum class Operator { nil, plus, minus, multiply, divide, modulus, power, sqrt, log2, log10, equals };

// text for logs and messages, eg. Operator::plus -> "+"
constexpr const char* operatorSymbol(Operator op) {
    switch (op) {
        case Operator::nil: return "nil";
        case Operator::plus: return "+";
        case Operator::minus: return "-";
        case Operator::multiply: return "*";
        case Operator::divide: return "/";
        case Operator::modulus: return "%";
        case Operator::power: return "^";
        case Operator::sqrt: return "sqrt";
        case Operator::log2: return "log2";
        case Operator::log10: return "log10";
        case Operator::equals: return "=";
    }
    return "?";
}
}  // namespace dtp
#endif  // DTP_OPERATOR_H
