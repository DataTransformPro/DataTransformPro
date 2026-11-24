#ifndef DTP_FORMULATOKEN_H
#define DTP_FORMULATOKEN_H

namespace dtp {

class FormulaToken {
   public:
    FormulaToken() = default;

    virtual ~FormulaToken() = default;

    FormulaToken(const FormulaToken&) = delete;

    FormulaToken(FormulaToken&&) = delete;

    FormulaToken& operator=(const FormulaToken&) = delete;

    FormulaToken& operator=(FormulaToken&&) = delete;
};

}  // namespace dtp

#endif
