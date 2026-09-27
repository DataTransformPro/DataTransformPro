#ifndef DTP_KERNELDENSITYALGORITHM_H
#define DTP_KERNELDENSITYALGORITHM_H
#include "VectorAlgorithm.h"

#include <memory>
#include <vector>

#include "KdePoint.h"

namespace dtp {

class KernelDensityAlgorithm : public VectorAlgorithm {
    std::vector<double> _sample;
    DensityVectorPtr _curve;

   public:
    KernelDensityAlgorithm();

    ~KernelDensityAlgorithm() override;

    KernelDensityAlgorithm(const KernelDensityAlgorithm&) = delete;

    KernelDensityAlgorithm(KernelDensityAlgorithm&&) = delete;

    KernelDensityAlgorithm& operator=(const KernelDensityAlgorithm&) = delete;

    KernelDensityAlgorithm& operator=(KernelDensityAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    bool valid() const override;

    DensityVectorPtr result() const;
};

}  // namespace dtp

#endif
