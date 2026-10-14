#include "MinAlgorithm.h"

#include <cmath>

namespace dtp {

MinAlgorithm::~MinAlgorithm() {
}

// NaN would count towards _n without ever changing _min, so it is skipped like SumAlgorithm
void MinAlgorithm::process(double v) {
    if (std::isnan(v)) return;

    if (v < _min) _min = v;
    _n++;
}

void MinAlgorithm::processNA() {
}

void MinAlgorithm::calculate() {
}

double MinAlgorithm::result() const {
    return _min;
}

bool MinAlgorithm::valid() const {
    return _n > 0;
}

}  // namespace dtp
