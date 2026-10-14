#include "StringAlgorithm.h"

#include <algorithm>
#include <limits>

namespace dtp {

StringAlgorithm::StringAlgorithm(size32 topN) : _maxCommonValues(topN) {
}

void StringAlgorithm::process(std::string_view val) {
    // clamp rather than wrap - a cell longer than size32 max reports the max length
    const auto n = static_cast<size32>(std::min<size_t>(val.length(), std::numeric_limits<size32>::max()));
    if (n < _shortest) _shortest = n;
    if (n > _longest) _longest = n;
    if (n == 0) _emptyCount++;

    // find commonest strings - look up by view first; only materialize an owning copy on a
    // miss, since val may point into a short-lived caller buffer that won't outlive this instance
    if (auto it = _valueCount.find(val); it != _valueCount.end()) {
        it->second++;
        return;
    }
    _valueCount.emplace(std::string(val), 1);
}

void StringAlgorithm::calculate() {
    if (_valueCount.empty()) {
        _shortest = 0;
        _longest = 0;
        _emptyCount = 0;
        return;
    }
    // rank views into the map's keys (stable - the map is not modified here) so high-cardinality
    // columns don't copy every distinct string just to keep the top few
    std::vector<CountedItem<std::string_view>> ranked;
    ranked.reserve(_valueCount.size());
    for (auto const& [text, count] : _valueCount) {
        ranked.emplace_back(text, count);
    }

    // only the top _maxCommonValues are ever returned, so partially sort just
    // that many instead of ordering every distinct value in the column
    const size_t topCount = std::min<size_t>(_maxCommonValues, ranked.size());
    std::ranges::partial_sort(ranked, ranked.begin() + topCount, std::greater<>());

    // materialise owning copies only for the returned top values
    _commonValues.clear();
    _commonValues.reserve(topCount);
    for (size_t i = 0; i < topCount; i++) {
        _commonValues.emplace_back(std::string(ranked[i].value), *ranked[i].count);
    }
}

size32 StringAlgorithm::shortest() const
{
    return _shortest;
}

size32 StringAlgorithm::longest() const
{
    return _longest;
}

size32 StringAlgorithm::emptyCount() const
{
    return _emptyCount;
}

const std::vector<CountedItem<std::string>>& StringAlgorithm::commonValues() const
{
    return _commonValues;
}

}  // namespace dtp
