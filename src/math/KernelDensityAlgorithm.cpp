#include "KernelDensityAlgorithm.h"

#include "KernelDensityEstimator.h"

#include <stdexcept>

namespace dtp {

KernelDensityAlgorithm::KernelDensityAlgorithm() {
    _curve = std::make_shared<std::vector<KdePoint> >();
}

KernelDensityAlgorithm::~KernelDensityAlgorithm() {
}

void KernelDensityAlgorithm::process(double v) {
    _sample.push_back(v);
}

void KernelDensityAlgorithm::processNA() {
}

/**
 * A failed estimate (e.g. bandwidth selection) leaves the curve empty, like the other algorithms
 */
void KernelDensityAlgorithm::calculate() {
    try {
        KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, _sample, _curve);
    } catch (const std::runtime_error&) {
        _curve->clear();
    }
}

DensityVectorPtr KernelDensityAlgorithm::result() const {
    return _curve;
}

/**
 * empty until calculate() succeeds with at least 2 finite observations
 * @return true if valid
 */
bool KernelDensityAlgorithm::valid() const {
    return !_curve->empty();
}

}  // namespace dtp
