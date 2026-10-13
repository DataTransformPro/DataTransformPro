#include "StringAlgorithm.h"

#include <algorithm>

namespace dtp {

StringAlgorithm::StringAlgorithm(size32 topN) : _maxCommonValues(topN) {
}

void StringAlgorithm::process(std::string_view val) {
    size32 n = val.length();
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
        _shortest = DTP_COUNT_UNDEFINED;
        _longest = DTP_COUNT_UNDEFINED;
        _emptyCount = DTP_COUNT_UNDEFINED;
        return;
    }
    _commonValues.clear();
    _commonValues.reserve(_valueCount.size());

    // trim commonest values down no more than 5
    for (auto const& [text, count] : _valueCount) {
        _commonValues.emplace_back(text, count);
    }

    // only the top _maxCommonValues are ever returned, so partially sort just
    // that many instead of ordering every distinct value in the column
    auto top = _commonValues.begin() + std::min<size_t>(_maxCommonValues, _commonValues.size());
    std::ranges::partial_sort(_commonValues, top, std::greater<>());

    // return top 5
    if (_commonValues.size() > _maxCommonValues) _commonValues.resize(_maxCommonValues);
}

}  // namespace dtp

namespace dtp {

size32 StringAlgorithm::shortest() const
{
    return _shortest;
}

size32 StringAlgorithm::longest() const
{
    return _longest;
}

void StringAlgorithm::setRows(size64 rows)
{
    _rows = rows;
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
