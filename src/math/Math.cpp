#include "Math.h"
#include <cmath>

namespace dtp {

// precsion 1 , 0 decimal place
// precsion 0.1 , 1 decimal place
// precsion 0.01 , 2 decimal places
// precsion 0.001 , 3 decimal places
double roundTo(double value, double precision) {
    return std::round(value / precision) * precision;
}

}  // namespace dtp
