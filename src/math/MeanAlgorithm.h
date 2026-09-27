#ifndef DTP_MEANALGORITHM_H
#define DTP_MEANALGORITHM_H
#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

class MeanAlgorithm : public ReduceAlgorithm {
    size32 _n = 0;
    double _sum = 0.0;
    double _mean = DTP_DOUBLE_UNDEFINED;

   public:
    MeanAlgorithm() = default;

    ~MeanAlgorithm() override;

    MeanAlgorithm(const MeanAlgorithm&) = delete;

    MeanAlgorithm(MeanAlgorithm&&) = delete;

    MeanAlgorithm& operator=(const MeanAlgorithm&) = delete;

    MeanAlgorithm& operator=(MeanAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
