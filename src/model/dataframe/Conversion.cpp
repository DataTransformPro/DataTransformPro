#include "Conversion.h"

#include <cmath>
#include <limits>

namespace dtp {

/**
 *
 * @param value static_cast<int>/static_cast<long> from a floating-point value that does not fit in the target integer type is undefined
 * behaviour per the C++ standard
 * @return false if value is not representable as an integer type (including NaN/inf, which fail
 *         both range comparisons and so need their own check)
 */
bool doubleIsInteger(double value) {
    if (!std::isfinite(value)) return false;
    if (value < static_cast<double>(std::numeric_limits<int>::min()) || value > static_cast<double>(std::numeric_limits<int>::max())) return false;
    const int i = static_cast<int>(value);
    return static_cast<double>(i) == value;
}

/**
 *
 * @param value static_cast<int>/static_cast<long> from a floating-point value that does not fit in the target integer type is undefined behaviour per the C++
 * standard
 * @return false if value is not representable as an long type (including NaN/inf)
 */
bool doubleIsLong(double value) {
    if (!std::isfinite(value)) return false;
    if (value < static_cast<double>(std::numeric_limits<long>::min()) || value >= -static_cast<double>(std::numeric_limits<long>::min())) return false;
    const long i = static_cast<long>(value);
    const double reverse = i;
    return reverse == value;
}

}  // namespace dtp
