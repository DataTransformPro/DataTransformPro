#ifndef DTP_MAXALGORITHM_H
#define DTP_MAXALGORITHM_H

#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

class MaxAlgorithm : public ReduceAlgorithm {
    double _max = DTP_DOUBLE_NEG_INFINITY;
    size64 _n = 0;

   public:
    MaxAlgorithm() = default;

    ~MaxAlgorithm() override;

    MaxAlgorithm(const MaxAlgorithm&) = delete;

    MaxAlgorithm(MaxAlgorithm&&) = delete;

    MaxAlgorithm& operator=(const MaxAlgorithm&) = delete;

    MaxAlgorithm& operator=(MaxAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
