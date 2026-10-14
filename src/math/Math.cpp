#include "Math.h"
#include <cmath>

namespace dtp {

// precision 1 , 0 decimal place
// precision 0.1 , 1 decimal place
// precision 0.01 , 2 decimal places
// precision 0.001 , 3 decimal places
// Fractional precisions such as 0.1 aren't exactly representable in binary floating point, so the
// result is the nearest double to the rounded value (e.g. 0.30000000000000004), not an exact decimal.
double roundTo(double value, double precision) {
    return std::round(value / precision) * precision;
}

}  // namespace dtp
