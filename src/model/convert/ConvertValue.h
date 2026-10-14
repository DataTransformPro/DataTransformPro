#ifndef DTP_CONVERTVALUE_H
#define DTP_CONVERTVALUE_H

#include <utility>

namespace dtp {

template <typename T>
struct ConvertValue {
    T data{};
    bool isNA = false;

    // default ctor is set to NA
    ConvertValue() : isNA(true) {
    }

    // sets NA explicitly; copy/move come from the rule of zero
    explicit ConvertValue(bool isNA) : isNA(isNA) {
    }

    void setValue(const T& val) {
        data = val;
        isNA = false;
    }

    void setValue(T&& val) {
        data = std::move(val);
        isNA = false;
    }

    void setNA() {
        isNA = true;
        data = T{};
    }

    void setValid() {
        isNA = false;
    }

    bool isValid() const {
        return isNA == false;
    }
};

}  // namespace dtp

#endif
