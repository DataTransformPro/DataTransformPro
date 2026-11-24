#ifndef DTP_FORMULA_H
#define DTP_FORMULA_H

namespace dtp {

class Formula {
   public:
    Formula() = default;

    ~Formula() = default;

    Formula(const Formula&) = delete;

    Formula(Formula&&) = delete;

    Formula& operator=(const Formula&) = delete;

    Formula& operator=(Formula&&) = delete;
};

}  // namespace dtp

#endif
