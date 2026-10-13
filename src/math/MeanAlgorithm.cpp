#include "MeanAlgorithm.h"

#include <cmath>

#include "Math.h"

namespace dtp {

MeanAlgorithm::~MeanAlgorithm() {
}

// NaN (from_chars accepts "nan") would poison the running sum, so it is skipped like MedianAlgorithm
void MeanAlgorithm::process(double v) {
    if (std::isnan(v)) return;

    _sum += v;
    _n++;
}

void MeanAlgorithm::processNA() {
}

void MeanAlgorithm::calculate() {
    if (_n > 0)
        _mean = _sum / _n;
    else
        _mean = DTP_DOUBLE_UNDEFINED;
}

double MeanAlgorithm::result() const {
    return _mean;
}

bool MeanAlgorithm::valid() const {
    return _n > 0;
}

}  // namespace dtp
