#include "CategoryAlgorithm.h"

#include <algorithm>

#include "Math.h"

namespace dtp {

CategoryAlgorithm::CategoryAlgorithm(const std::string& columnName)  {
    _category = std::make_shared<Category>(columnName);
}

void CategoryAlgorithm::process(std::string_view cell) {
    if (cell.length() == 0)
        return; //don't count as  a row of data
    // key on the Category-owned label (node-stable), not the caller's buffer
    const std::string_view label = _category->getLabel(_category->addLabel(cell));
    _labelCounts[label]++;
    _rows++;
}

// derived from _labelStatistics so both share one ordering
std::vector<StringCount> CategoryAlgorithm::labelCounts() const {
    std::vector<StringCount> result;
    result.reserve(_labelStatistics.size());
    for (const LabelStatistic& statistic : _labelStatistics) {
        result.emplace_back(statistic.label, statistic.count);
    }
    return result;
}

const std::vector<LabelStatistic>& CategoryAlgorithm::labelStatistics() const {
    return _labelStatistics;
}

void CategoryAlgorithm::calculate() {
    // calculate percentages when we are done
    _labelStatistics.clear();
    _labelStatistics.reserve(_labelCounts.size());
    for (const auto& [label, count] : _labelCounts) {
        const double percentage = roundTo((count / static_cast<double>(_rows)) * 100.0);
        _labelStatistics.push_back({label, count, percentage});
    }
    // count descending, ties broken by label descending
    std::ranges::sort(_labelStatistics, [](const LabelStatistic& a, const LabelStatistic& b) {
        if (a.count != b.count) return a.count > b.count;
        return a.label > b.label;
    });
}

size32 CategoryAlgorithm::rows() const {
    return _rows;
}

CategoryPtr CategoryAlgorithm::category() const {
    return _category;
}

}  // namespace dtp
