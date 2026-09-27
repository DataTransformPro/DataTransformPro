#ifndef DTP_MEDIANALGORITHM_H
#define DTP_MEDIANALGORITHM_H
#include <vector>

#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

// return as double for simplicity
class MedianAlgorithm : public ReduceAlgorithm {
    std::vector<double> _data;
    double _median = DTP_DOUBLE_UNDEFINED;

   public:
    MedianAlgorithm() = default;

    ~MedianAlgorithm() override;

    MedianAlgorithm(const MedianAlgorithm&) = delete;
    MedianAlgorithm(MedianAlgorithm&&) = delete;
    MedianAlgorithm& operator=(const MedianAlgorithm&) = delete;
    MedianAlgorithm& operator=(MedianAlgorithm&&) = delete;

    void process(double v) override;

    void processNA() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
