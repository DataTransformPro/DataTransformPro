#ifndef DTP_SUMALGORITHM_H
#define DTP_SUMALGORITHM_H
#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

class SumAlgorithm : public ReduceAlgorithm {
    size64 _n = 0;
    double _sum = 0.0;

   public:
    SumAlgorithm() = default;

    ~SumAlgorithm() override;

    SumAlgorithm(const SumAlgorithm&) = delete;

    SumAlgorithm(SumAlgorithm&&) = delete;

    SumAlgorithm& operator=(const SumAlgorithm&) = delete;

    SumAlgorithm& operator=(SumAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
