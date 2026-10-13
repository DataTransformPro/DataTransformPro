#include "SumAlgorithm.h"

#include <cmath>

namespace dtp {

SumAlgorithm::~SumAlgorithm() {
}

// NaN (from_chars accepts "nan") would poison the running sum, so it is skipped like MedianAlgorithm
void SumAlgorithm::process(double v) {
    if (std::isnan(v)) return;

    _sum += v;
    _n++;
}

void SumAlgorithm::processNA() {
}

void SumAlgorithm::calculate() {
}

double SumAlgorithm::result() const {
    return _n > 0 ? _sum : DTP_DOUBLE_UNDEFINED;
}

bool SumAlgorithm::valid() const {
    return _n > 0;
}

}  // namespace dtp
