#include "KernelDensityAlgorithm.h"

#include "KernelDensityEstimator.h"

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

void KernelDensityAlgorithm::calculate() {
    KernelDensityEstimator::estimateDensityFunction(BandwidthSelector::SheatherJones, _sample, _curve);
}

DensityVectorPtr KernelDensityAlgorithm::result() const {
    return _curve;
}

bool KernelDensityAlgorithm::valid() const {
    return _sample.size() > 1;  // at least 2 observations required
}

}  // namespace dtp
