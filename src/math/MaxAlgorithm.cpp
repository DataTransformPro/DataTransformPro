#include "MaxAlgorithm.h"

namespace dtp {

MaxAlgorithm::~MaxAlgorithm() {
}

void MaxAlgorithm::process(double v) {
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
