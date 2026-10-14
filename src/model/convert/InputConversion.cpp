#include "InputConversion.h"

#include <utility>

namespace dtp {

bool InputConversion::empty() const {
    return _mappings.empty();
}

const std::vector<InputMapping>& InputConversion::mappings() const {
    return _mappings;
}

void InputConversion::addMapping(size32 col, ColumnType input, ColumnType output, const std::string& dateFormat) {
    _mappings.emplace_back(col, input, output, dateFormat);
}

void InputConversion::addMapping(const InputMapping& mapping) {
    _mappings.push_back(mapping);
}

}  // namespace dtp
