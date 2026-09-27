#include "IntegerColumnConverter.h"

#include <charconv>

namespace dtp {

IntegerColumnConverter::IntegerColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

const ConvertValue<std::int64_t>& IntegerColumnConverter::transformCell(const char* input, size_t len) {
    std::int64_t number = 0;
    std::from_chars_result result = std::from_chars(input, input + len, number);

    // second check  (input + len) - malformed integer fields with trailing garbage (eg. 123abc) are silently accepted as
    // truncated valid integers instead of being flagged NA
    if (result.ec == std::errc{} && result.ptr == input + len)
        _value.setValue(number);
    else
        _value.setNA();
    return _value;
}

const ConvertValue<std::int64_t>& IntegerColumnConverter::transformCell(const std::string& input) {
    return transformCell(input.data(), input.size());
}

void IntegerColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_INTEGER);
}

// return smallest numeric Atom type to save space
ColumnType IntegerColumnConverter::cellType() const {
    if (_value.isNA) return NAColumn;

    return integerColumn;
}

IntegerColumnConverterPtr IntegerColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    IntegerColumnConverterPtr converter = std::make_shared<IntegerColumnConverter>(columnName, index);
    return converter;
}

}  // namespace dtp
