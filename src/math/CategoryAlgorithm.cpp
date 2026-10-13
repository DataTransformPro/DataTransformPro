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

std::vector<StringCount> CategoryAlgorithm::labelCounts() const {
    std::vector<StringCount> result;
    for (auto& [label, count] : _labelCounts) {
        result.emplace_back(label, count);
    }
    std::ranges::sort(result, std::greater<>());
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
        const double percentage = roundTo((count / (double)_rows) * 100.0);
        _labelStatistics.push_back({label, count, percentage});
    }
    // same order as labelCounts(): count descending, ties broken by label descending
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
