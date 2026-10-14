#include "KernelDensityAlgorithm.h"

#include "KernelDensityEstimator.h"
#include "MathException.h"

namespace dtp {

KernelDensityAlgorithm::KernelDensityAlgorithm() {
    _curve = std::make_shared<const DensityVector>();
}

KernelDensityAlgorithm::~KernelDensityAlgorithm() = default;

void KernelDensityAlgorithm::process(double v) {
    _sample.push_back(v);
}

void KernelDensityAlgorithm::processNA() {
}

/**
 * A failed estimate (e.g. bandwidth selection) leaves the curve empty, like the other algorithms.
 * A new curve is allocated each time, so a curve already handed out by result() is never modified.
 */
void KernelDensityAlgorithm::calculate() {
    try {
        _curve = std::make_shared<const DensityVector>(KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, _sample));
    } catch (const MathException&) {
        _curve = std::make_shared<const DensityVector>();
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
