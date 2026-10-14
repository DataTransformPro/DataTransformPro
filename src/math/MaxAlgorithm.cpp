#include "MaxAlgorithm.h"

#include <cmath>

namespace dtp {

MaxAlgorithm::~MaxAlgorithm() {
}

// NaN would count towards _n without ever changing _max, so it is skipped like SumAlgorithm
void MaxAlgorithm::process(double v) {
    if (std::isnan(v)) return;

    if (v > _max) _max = v;
    _n++;
}

void MaxAlgorithm::processNA() {
}

void MaxAlgorithm::calculate() {
}

double MaxAlgorithm::result() const {
    return _max;
}

bool MaxAlgorithm::valid() const {
    return _n > 0;
}

}  // namespace dtp
