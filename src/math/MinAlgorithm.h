#ifndef DTP_MINALGORITHM_H
#define DTP_MINALGORITHM_H
#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

class MinAlgorithm : public ReduceAlgorithm {
    double _min = DTP_DOUBLE_POS_INFINITY;
    size64 _n = 0;

   public:
    MinAlgorithm() = default;

    ~MinAlgorithm() override;

    MinAlgorithm(const MinAlgorithm&) = delete;

    MinAlgorithm(MinAlgorithm&&) = delete;

    MinAlgorithm& operator=(const MinAlgorithm&) = delete;

    MinAlgorithm& operator=(MinAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
