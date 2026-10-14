#include "RealColumnConverter.h"

#include <charconv>

namespace dtp {

RealColumnConverter::RealColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

const ConvertValue<double>& RealColumnConverter::transformCell(const char* input, size_t len) {
    // std::from_chars does not accept a leading '+', but "+1.5" is a valid real in CSV data. Skip a
    // single '+' - but not when a second sign follows, or "+-1.5" would be read as -1.5
    if (len > 1 && input[0] == '+' && input[1] != '-' && input[1] != '+') {
        ++input;
        --len;
    }

    double number = 0;
    std::from_chars_result result = std::from_chars(input, input + len, number);

    // the ptr check requires the whole field to be consumed, so trailing garbage (eg. 123.4abc) is
    // rejected as NA rather than accepted as a truncated real - keep this consistent with
    // IntegerColumnConverter's equivalent overload
    if (result.ec == std::errc{} && result.ptr == input + len)
        _value.setValue(number);
    else
        _value.setNA();
    return _value;
}

const ConvertValue<double>& RealColumnConverter::transformCell(const std::string& input) {
    return transformCell(input.data(), input.size());
}

ColumnType RealColumnConverter::cellType() const {
    if (_value.isNA) return NAColumn;
    return realColumn;
}

void RealColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_REAL);
}

RealColumnConverterPtr RealColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    RealColumnConverterPtr converter = std::make_shared<RealColumnConverter>(columnName, index);
    return converter;
}

}  // namespace dtp
