#include "IntegerColumnConverter.h"

#include <charconv>

namespace dtp {

IntegerColumnConverter::IntegerColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

const ConvertValue<std::int64_t>& IntegerColumnConverter::transformCell(const char* input, size_t len) {
    std::int64_t number = 0;
    std::from_chars_result result = std::from_chars(input, input + len, number);

    // the ptr check requires the whole field to be consumed, so trailing garbage (eg. 123abc) is
    // rejected as NA rather than accepted as a truncated integer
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

// type of the last transformed cell: NAColumn if it failed to parse, otherwise integerColumn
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
