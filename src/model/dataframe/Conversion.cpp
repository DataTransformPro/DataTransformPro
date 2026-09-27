#include "Conversion.h"

namespace dtp {

/**
 *
 * @param value static_cast<int>/static_cast<long> from a floating-point value that does not fit in the target integer type is undefined
 * behaviour per the C++ standard
 * @return false if value is not representable as an integer type
 */
bool doubleIsInteger(double value) {
    if (value < static_cast<double>(std::numeric_limits<int>::min()) || value > static_cast<double>(std::numeric_limits<int>::max())) return false;
    const int i = static_cast<int>(value);
    return static_cast<double>(i) == value;
}

/**
 *
 * @param value static_cast<int>/static_cast<long> from a floating-point value that does not fit in the target integer type is undefined behaviour per the C++
 * standard
 * @return false if value is not representable as an long type
 */
bool doubleIsLong(double value) {
    if (value < static_cast<double>(std::numeric_limits<long>::min()) || value >= -static_cast<double>(std::numeric_limits<long>::min())) return false;
    const long i = static_cast<long>(value);
    const double reverse = i;
    return reverse == value;
}

}  // namespace dtp
