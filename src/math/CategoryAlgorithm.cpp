#include "CategoryAlgorithm.h"

#include <algorithm>

#include "Math.h"

namespace dtp {

CategoryAlgorithm::CategoryAlgorithm(const std::string& columnName)  {
    _category = std::make_shared<Category>(columnName);
}

void CategoryAlgorithm::process(std::string_view cell) {
    const size32 index = _category->getIndex(cell);
    if (cell.length() == 0)
        return; //don't count as  a row of data
    if (index == Category::EMPTY_INDEX) {
        // new label for category
        _category->addLabel(cell);
        _labelCounts[cell]++;
    }
    else {
        _labelCounts[cell]++;
    }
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

std::vector<StringPercentage> CategoryAlgorithm::labelPercentages() const {
    std::vector<CountedItem<std::string_view, double>> result;
    for (auto& [label, percent] : _labelPercentages) {
        result.emplace_back(label, percent);
    }
    std::ranges::sort(result, std::greater<>());
    return result;
}

void CategoryAlgorithm::calculate() {
    // calculate percentages when we are done
    for (auto& labelCount : _labelCounts) {
        double percentage = roundTo((labelCount.second / (double)_rows) * 100.0);
        _labelPercentages[labelCount.first] = percentage;
    }
}

size32 CategoryAlgorithm::rows() const {
    return _rows;
}

CategoryPtr CategoryAlgorithm::category() const {
    return _category;
}

}  // namespace dtp
