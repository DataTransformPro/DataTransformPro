#ifndef DTP_MATH_H
#define DTP_MATH_H
#include "core/Global.h"

#include <cmath>
#include <limits>

namespace dtp {

// UNDEFINED
// NaN rather than +infinity, so a legitimately infinite sum/max/mean is not mistaken for "no value".
// NaN never compares equal, so test with isUndefined(), not ==
constexpr double DTP_DOUBLE_UNDEFINED = std::numeric_limits<double>::quiet_NaN();

constexpr size32 DTP_SIZE32_UNDEFINED = std::numeric_limits<size32>::max();

constexpr size16 DTP_SIZE16_UNDEFINED = std::numeric_limits<size16>::max();

inline bool isUndefined(double value) {
    return std::isnan(value);
}

// LIMITS
constexpr double DTP_DOUBLE_MAX = std::numeric_limits<double>::max();

constexpr double DTP_DOUBLE_MIN = std::numeric_limits<double>::min();

constexpr double DTP_DOUBLE_NEG_INFINITY = -std::numeric_limits<double>::infinity();

constexpr double DTP_DOUBLE_POS_INFINITY = std::numeric_limits<double>::infinity();

constexpr size64 DTP_SIZE64_MAX = std::numeric_limits<size64>::max();

constexpr int DTP_INTEGER_MAX = std::numeric_limits<int>::max();

constexpr size32 DTP_SIZE32_MAX = std::numeric_limits<size32>::max();

// when we cannot assign a numeric value to a positive integer count
constexpr int DTP_COUNT_UNDEFINED = -1;

double roundTo(double value, double precision = 0.1);

}  // namespace dtp

#endif
