#include "MedianAlgorithm.h"

#include <algorithm>
#include <bit>
#include <cmath>

#include "Math.h"

namespace dtp {

namespace {

constexpr std::uint64_t SIGN_BIT = 0x8000'0000'0000'0000;
constexpr size32 RADIX_BITS = 16;
constexpr size64 BUCKETS = size64{1} << RADIX_BITS;

// maps a double to a key whose unsigned order matches the double's order - positives get the sign
// bit set so they sort above negatives, negatives have every bit flipped so larger magnitudes sort lower
std::uint64_t orderedKey(double v) {
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(v);
    return (bits & SIGN_BIT) ? ~bits : (bits | SIGN_BIT);
}

}  // namespace

MedianAlgorithm::~MedianAlgorithm() {
}

void MedianAlgorithm::reserve(size64 n) {
    _data.reserve(std::min(n, BUFFER_LIMIT));
}

// NaN breaks the strict weak ordering nth_element relies on (undefined behaviour), so it is skipped
void MedianAlgorithm::process(double v) {
    if (std::isnan(v)) return;

    switch (_pass) {
        case Pass::buffer:
            if (_data.size() < BUFFER_LIMIT) {
                _data.push_back(v);
                _rangeMin = std::min(_rangeMin, v);
                _rangeMax = std::max(_rangeMax, v);
                return;
            }
            startHistogram();
            addToHistogram(v, orderedKey(v));
            break;
        case Pass::histogram:
            addToHistogram(v, orderedKey(v));
            break;
        case Pass::collect:
            addToCollect(v, orderedKey(v));
            break;
        case Pass::done:
            break;
    }
}

void MedianAlgorithm::processNA() {
}

void MedianAlgorithm::resetPassStats() {
    _rangeMin = std::numeric_limits<double>::infinity();
    _rangeMax = -std::numeric_limits<double>::infinity();
    _maxBelow = -std::numeric_limits<double>::infinity();
}

// buffer overflowed - histogram what was buffered so far, then release the buffer. The range
// min/max tracked while buffering carry over
void MedianAlgorithm::startHistogram() {
    _histogram.assign(BUCKETS, 0);
    for (const double d : _data) _histogram[orderedKey(d) >> (64 - RADIX_BITS)]++;
    std::vector<double>().swap(_data);  // clear() would keep the capacity
    _pass = Pass::histogram;
}

void MedianAlgorithm::addToHistogram(double v, std::uint64_t key) {
    if (_prefixBits > 0) {
        const std::uint64_t top = key >> (64 - _prefixBits);
        if (top < _prefix) {
            _maxBelow = std::max(_maxBelow, v);
            return;
        }
        if (top > _prefix) return;
    }
    _histogram[(key >> (64 - RADIX_BITS - _prefixBits)) & (BUCKETS - 1)]++;
    _rangeMin = std::min(_rangeMin, v);
    _rangeMax = std::max(_rangeMax, v);
}

void MedianAlgorithm::addToCollect(double v, std::uint64_t key) {
    // _prefixBits is 16..64 here, so the shift is always valid
    const std::uint64_t top = key >> (64 - _prefixBits);
    if (top < _prefix) {
        _maxBelow = std::max(_maxBelow, v);
        return;
    }
    if (top > _prefix) return;
    _rangeMin = std::min(_rangeMin, v);
    _rangeMax = std::max(_rangeMax, v);
    // all 64 bits fixed means every value in range is identical - _rangeMin is enough
    if (_prefixBits < 64) _data.push_back(v);
}

// called at the end of a histogram pass: narrows the prefix range to the bucket holding the upper
// median. Returns true if another pass is needed
bool MedianAlgorithm::selectBucket() {
    if (_prefixBits == 0) {
        _count = 0;
        for (const size64 c : _histogram) _count += c;
    }

    // every value left in range is identical - nothing to narrow
    if (_rangeMin == _rangeMax) {
        _pass = Pass::done;
        return false;
    }

    const size64 target = _count / 2 - _below;  // rank of the upper median within the range
    size64 cumulative = 0;
    size64 bucket = 0;
    for (; bucket < BUCKETS - 1; ++bucket) {
        if (cumulative + _histogram[bucket] > target) break;
        cumulative += _histogram[bucket];
    }
    const size64 bucketCount = _histogram[bucket];

    _below += cumulative;
    _prefix = (_prefix << RADIX_BITS) | bucket;
    _prefixBits += RADIX_BITS;
    resetPassStats();

    if (bucketCount > BUFFER_LIMIT && _prefixBits < 64) {
        std::ranges::fill(_histogram, 0);
        return true;  // another histogram pass on the next 16 bits
    }

    std::vector<size64>().swap(_histogram);
    if (_prefixBits < 64) _data.reserve(bucketCount);
    _pass = Pass::collect;
    return true;
}

bool MedianAlgorithm::nextPass() {
    switch (_pass) {
        case Pass::buffer:
            _count = _data.size();
            _pass = Pass::done;
            return false;
        case Pass::histogram:
            return selectBucket();
        case Pass::collect:
        case Pass::done:
            _pass = Pass::done;
            return false;
    }
    return false;
}

void MedianAlgorithm::calculate() {
    // single-pass callers never call nextPass() - fine while everything fit in the buffer
    if (_pass == Pass::buffer) nextPass();

    _resolved = false;
    _median = DTP_DOUBLE_UNDEFINED;
    if (_pass != Pass::done || _count == 0) return;  // radix passes were not completed

    const size64 hi = _count / 2;  // ranks of the upper and lower medians (equal when count is odd)
    const size64 lo = (_count - 1) / 2;

    double upper = _rangeMin;
    double lowerInRange = _rangeMin;
    if (_rangeMin != _rangeMax) {
        const size64 hiRel = hi - _below;
        if (hiRel >= _data.size()) return;  // values differed between passes

        // nth_element only guarantees data[hiRel] is in its sorted position and everything before
        // it is <= it - avoids a full O(n log n) sort just to read the one or two middle elements.
        // The lower median is then the largest of the (unsorted) left partition
        std::ranges::nth_element(_data, _data.begin() + hiRel);
        upper = _data[hiRel];
        if (hiRel > 0) lowerInRange = *std::ranges::max_element(_data.begin(), _data.begin() + hiRel);
    }

    if (lo == hi)
        _median = upper;
    else
        _median = ((lo >= _below ? lowerInRange : _maxBelow) + upper) / 2.0;
    _resolved = true;
}

double MedianAlgorithm::result() const {
    return _median;
}

bool MedianAlgorithm::valid() const {
    return _resolved;
}

}  // namespace dtp
