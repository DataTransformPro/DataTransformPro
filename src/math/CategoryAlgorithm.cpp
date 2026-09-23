#include "CategoryAlgorithm.h"

#include <algorithm>

#include "Math.h"

CategoryAlgorithm::CategoryAlgorithm(const CategoryPtr& category) : _category(category) {
}

void CategoryAlgorithm::process(size16 index) {
    std::string label = _category->getLabel(index);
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

std::vector<StringPercentage> CategoryAlgorithm::labelPercentages() const {
    std::vector<CountedItem<std::string, double>> result;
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
