#include "InputConversion.h"

#include <algorithm>
#include <utility>

namespace dtp {

bool InputConversion::empty() const {
    return _mappings.empty();
}

const std::vector<InputMapping>& InputConversion::mappings() const {
    return _mappings;
}

void InputConversion::addMapping(int col, ColumnType input, ColumnType output, const std::string& dateFormat) {
    _mappings.emplace_back(col, input, output, dateFormat);
}

void InputConversion::addMapping(const InputMapping& mapping) {
    _mappings.push_back(mapping);
}

bool InputConversion::operator==(const InputConversion& other) const {
    return _mappings.size() == other._mappings.size() && std::equal(_mappings.begin(), _mappings.end(), other._mappings.begin());
}

}  // namespace dtp
