#include "Category.h"

namespace dtp {

Category::Category(const std::string& name) : _name(name) {
}

const std::string& Category::name() const {
    return _name;
}

// assumes label is clean  - no WS, trimmed etc
size32 Category::addLabel(std::string_view label) {
    const auto it = _labelMap.find(label);
    if (it != _labelMap.end()) return it->second;

    _count++;
    _labelMap.emplace(std::string(label), _count);
    _labels.emplace_back(label);
    return _count;
}

// return empty string if not found
const std::string& Category::getLabel(size32 index) const {
    if (index == EMPTY_INDEX || index > _labels.size()) return EMPTY_STRING;
    return _labels[index - 1];
}

size32 Category::getIndex(std::string_view label) const {
    const auto it = _labelMap.find(label);
    if (it == _labelMap.end()) return EMPTY_INDEX;
    return it->second;
}

size32 Category::size() const {
    return _count;
}

}  // namespace dtp
