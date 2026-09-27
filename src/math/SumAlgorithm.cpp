#include "SumAlgorithm.h"

namespace dtp {

SumAlgorithm::~SumAlgorithm() {
}

void SumAlgorithm::process(double v) {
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
