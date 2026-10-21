#include "Conversion.h"

#include <cmath>
#include <limits>

#include "core/Global.h"

namespace dtp {

/**
 *
 * @param value floating-point value to test
 * @return false if value is not representable as an integer type (including NaN/inf, which fail
 *         both range comparisons and so need their own check)
 * @note the range is checked before casting: static_cast<int> from a floating-point value that does
 *       not fit in int is undefined behaviour per the C++ standard
 */
bool doubleIsInteger(double value) {
    if (!std::isfinite(value)) return false;
    if (value < static_cast<double>(std::numeric_limits<int>::min()) || value > static_cast<double>(std::numeric_limits<int>::max())) return false;
    const int i = static_cast<int>(value);
    return static_cast<double>(i) == value;
}

/**
 *
 * @param value floating-point value to test
 * @return false if value is not representable as an int64 (including NaN/inf)
 * @note the range is checked before casting: static_cast<int64> from a floating-point value that does
 *       not fit in int64 is undefined behaviour per the C++ standard
 */
bool doubleIsInt64(double value) {
    if (!std::isfinite(value)) return false;
    if (value < static_cast<double>(std::numeric_limits<int64>::min()) || value >= -static_cast<double>(std::numeric_limits<int64>::min())) return false;
    const int64 i = static_cast<int64>(value);
    const double reverse = i;
    return reverse == value;
}

}  // namespace dtp
