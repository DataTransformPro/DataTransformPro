#ifndef DTP_MATH_H
#define DTP_MATH_H
#include "core/Global.h"

#include <limits>

namespace dtp {

// UNDEFINED
constexpr double DTP_DOUBLE_UNDEFINED = std::numeric_limits<double>::infinity();

constexpr size32 DTP_SIZE32_UNDEFINED = std::numeric_limits<size32>::max();

constexpr size16 DTP_SIZE16_UNDEFINED = std::numeric_limits<size16>::max();

// LIMITS
constexpr double DTP_DOUBLE_MAX = std::numeric_limits<double>::max();

constexpr double DTP_DOUBLE_MIN = std::numeric_limits<double>::lowest();

constexpr float DTP_FLOAT_MAX = std::numeric_limits<float>::max();

constexpr float DTP_FLOAT_MIN = std::numeric_limits<float>::lowest();

// floats have about 7 digits of precision
constexpr float DTP_FLOAT_MIN_PRACTICAL = 0.00001;

constexpr double DTP_DOUBLE_NEG_INFINITY = -std::numeric_limits<double>::infinity();

constexpr double DTP_DOUBLE_POS_INFINITY = std::numeric_limits<double>::infinity();

// this ensures min of 64 bits across all OSs, rather than possibly being 32 bits on Windows (&*^%!!)
constexpr size64 DTP_SIZE64_MAX = std::numeric_limits<size64>::max();

constexpr size64 DTP_SIZE64_MIN = std::numeric_limits<size64>::lowest();

constexpr int DTP_INTEGER_MAX = std::numeric_limits<int>::max();

constexpr size32 DTP_SIZE32_MAX = std::numeric_limits<size32>::max();

// when we cannot assign a numeric value to a positive integer count
constexpr int DTP_COUNT_UNDEFINED = -1;

constexpr int DTP_INTEGER_MIN = std::numeric_limits<int>::lowest();

constexpr short DTP_SHORT_MAX = std::numeric_limits<short>::max();

constexpr short DTP_SHORT_MIN = std::numeric_limits<short>::lowest();

constexpr int8_t DTP_BYTE_MAX = std::numeric_limits<int8_t>::max();

constexpr int8_t DTP_BYTE_MIN = std::numeric_limits<int8_t>::lowest();

double roundTo(double value, double precision = 0.1);

}  // namespace dtp

#endif
