#include "MeanAlgorithm.h"
#include "Math.h"

namespace dtp {

MeanAlgorithm::~MeanAlgorithm() {
}

void MeanAlgorithm::process(double v) {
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
