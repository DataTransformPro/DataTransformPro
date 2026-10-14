#ifndef DTP_MEDIANALGORITHM_H
#define DTP_MEDIANALGORITHM_H
#include <cstdint>
#include <limits>
#include <vector>

#include "Math.h"
#include "VectorAlgorithm.h"

namespace dtp {

// Exact median, returned as double for simplicity.
//
// Up to BUFFER_LIMIT values are buffered and the median calculated the standard way with a single pass.
// For data sets larger than that, the buffer is dropped and a radix-select is used instead: each pass counts a
// 65536-bucket histogram over the top 16 bits of an order-preserving key, narrowing down to the
// bucket holding the median, and a final pass collects just that bucket. If that bucket still holds
// more than BUFFER_LIMIT values (e.g. duplicate-heavy columns), further histogram passes narrow on
// the next 16 bits. Memory stays at roughly BUFFER_LIMIT values, at the cost of usually 2 passes and
// at worst 5 (up to 4 histogram passes plus the collect pass), each a full re-read of the column.

class MedianAlgorithm : public ReduceAlgorithm {
   public:
    static constexpr size64 BUFFER_LIMIT = 100'000;

   private:
    enum class Pass { buffer, histogram, collect, done };

    Pass _pass = Pass::buffer;
    std::vector<double> _data;       // every value (buffer pass) or the median's bucket (collect pass)
    std::vector<size64> _histogram;  // only allocated once BUFFER_LIMIT is exceeded
    size64 _count = 0;               // non-NaN values seen in the first pass
    size64 _below = 0;               // values whose key sorts before the current prefix range
    std::uint64_t _prefix = 0;       // top _prefixBits bits of the key shared by the median's range
    size32 _prefixBits = 0;
    // min/max of values inside the prefix range this pass, and the largest value below it (the
    // lower median of an even count can fall just below the range)
    double _rangeMin = std::numeric_limits<double>::infinity();
    double _rangeMax = -std::numeric_limits<double>::infinity();
    double _maxBelow = -std::numeric_limits<double>::infinity();
    bool _resolved = false;
    double _median = DTP_DOUBLE_UNDEFINED;

    void resetPassStats();

    void startHistogram();

    void addToHistogram(double v, std::uint64_t key);

    void addToCollect(double v, std::uint64_t key);

    bool selectBucket();

   public:
    MedianAlgorithm() = default;

    ~MedianAlgorithm() override;

    MedianAlgorithm(const MedianAlgorithm&) = delete;

    MedianAlgorithm(MedianAlgorithm&&) = delete;

    MedianAlgorithm& operator=(const MedianAlgorithm&) = delete;

    MedianAlgorithm& operator=(MedianAlgorithm&&) = delete;

    // pre-allocate for an expected number of values (an upper bound is fine) to avoid regrowth
    // copies and the old+new buffer peak on large columns. Capped at BUFFER_LIMIT
    void reserve(size64 n);

    void process(double v) override;

    void processNA() override;

    // ends the current pass. true means the caller must process() the same values again and then
    // call nextPass() again. Never true for BUFFER_LIMIT values or fewer
    bool nextPass() override;

    void calculate() override;

    double result() const override;

    bool valid() const override;
};

}  // namespace dtp

#endif
