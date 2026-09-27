#include "MinAlgorithm.h"

namespace dtp {

MinAlgorithm::~MinAlgorithm() {
}

void MinAlgorithm::process(double v) {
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
