#ifndef DTP_NUMERICFUNCTION_H
#define DTP_NUMERICFUNCTION_H
#include <array>
#include <charconv>
#include <cmath>
#include <concepts>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>

#include "core/Global.h"
#include "core/StrUtil.h"

// functions used in Function step to convert one field to another.
// Integer results that do not fit in T throw instead of wrapping around.
namespace dtp {

template <strutil::Numeric T>
constexpr T add(T input1, T input2) {
    if constexpr (std::integral<T>) {
        if (input2 > 0 && input1 > std::numeric_limits<T>::max() - input2) {
            throw std::overflow_error("add overflows");
        }
        if (input2 < 0 && input1 < std::numeric_limits<T>::min() - input2) {
            throw std::underflow_error("add underflows");
        }
    }
    return input1 + input2;
}

template <strutil::Numeric T>
constexpr T subtract(T input1, T input2) {
    if constexpr (std::integral<T>) {
        if (input2 > 0 && input1 < std::numeric_limits<T>::min() + input2) {
            throw std::underflow_error("subtract underflows");
        }
        if (input2 < 0 && input1 > std::numeric_limits<T>::max() + input2) {
            throw std::overflow_error("subtract overflows");
        }
    }
    return input1 - input2;
}

template <strutil::Numeric T>
constexpr T increment(T input) {
    return add(input, T{1});
}

template <strutil::Numeric T>
constexpr T decrement(T input) {
    return subtract(input, T{1});
}

/**
 * integer input gives the integer square root, rounded down (sqrt(10u) == 3).
 * Negative integer input throws; negative floating point input gives NaN, as std::sqrt does.
 */
template <strutil::Numeric T>
T squareRoot(T input) {
    if constexpr (std::floating_point<T>) {
        return std::sqrt(input);
    } else {
        if (input < 0) {
            throw std::domain_error("sqrt of a negative number");
        }
        if (input < 2) {
            return input;
        }
        // estimate in floating point, then correct the rounding error of large values.
        // compare with division so the check itself cannot overflow
        auto root = static_cast<T>(std::sqrt(static_cast<long double>(input)));
        while (root > input / root) {
            --root;
        }
        while (root + 1 <= input / (root + 1)) {
            ++root;
        }
        return root;
    }
}

/**
 * shortest text that reads back to the same value: 1.5 -> "1.5", 100.0 -> "100", 1e20 -> "1e+20".
 * Not std::to_string, which gives fixed 6 decimals ("1.500000") and loses small values ("0.000000").
 * NaN and infinity give "nan", "inf", "-inf", which toReal (StringFunction.h) reads back.
 */
template <strutil::Numeric T>
std::string toString(T input) {
    std::array<char, 64> buffer{};
    const auto [ptr, ec] = std::to_chars(buffer.data(), buffer.data() + buffer.size(), input);
    if (ec != std::errc{}) {
        throw std::length_error("toString buffer too small");
    }
    return std::string(buffer.data(), ptr);
}

/**
 * 0 is false and 1 is true, matching toBool(std::string_view) in StringFunction.h ("0"/"1").
 * Any other value (2, -1, 0.5, infinity, NaN) throws std::domain_error. -0.0 equals 0, so it is false.
 */
template <strutil::Numeric T>
constexpr bool toBool(T input) {
    if (input == T{0}) {
        return false;
    }
    if (input == T{1}) {
        return true;
    }
    throw std::domain_error("toBool accepts only 0 or 1");
}

}  // namespace dtp

#endif  // DTP_NUMERICFUNCTION_H
