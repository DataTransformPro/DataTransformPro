#include "MedianAlgorithm.h"

#include <algorithm>

#include "Math.h"

namespace dtp {

MedianAlgorithm::~MedianAlgorithm() {
}

void MedianAlgorithm::process(double v) {
    _data.push_back(v);
}

void MedianAlgorithm::processNA() {
}

// assume data is not sorted
void MedianAlgorithm::calculate() {
    size32 n = _data.size();
    if (n == 0) {
        _median = DTP_DOUBLE_UNDEFINED;
        return;
    }

    // nth_element only guarantees data[mid] is in its sorted position and everything before it
    // is <= it - avoids a full O(n log n) sort just to read the one or two middle elements
    size32 mid = n / 2;
    std::ranges::nth_element(_data, _data.begin() + mid);

    if (n % 2 == 0) {
        // data[mid] is the upper median; the lower median is the largest of the (unsorted) left
        // partition, found in one more O(n) scan
        double lower = *std::ranges::max_element(_data.begin(), _data.begin() + mid);
        _median = (lower + _data[mid]) / 2.0;
    } else
        _median = _data[mid];
}

double MedianAlgorithm::result() const {
    return _median;
}

bool MedianAlgorithm::valid() const {
    return !_data.empty();
}

}  // namespace dtp
