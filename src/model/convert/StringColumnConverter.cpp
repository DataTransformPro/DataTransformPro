#include "StringColumnConverter.h"

namespace dtp {

StringColumnConverter::StringColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

const ConvertValue<std::string>& StringColumnConverter::transformCell(const char* input, size_t len) {
    _value.setValue(std::string(input, len));
    return _value;
}

const ConvertValue<std::string>& StringColumnConverter::transformCell(const std::string& input) {
    _value.setValue(input);
    return _value;
}

ColumnType StringColumnConverter::cellType() const {
    return characterColumn;
}

void StringColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_STRING);
}

StringColumnConverterPtr StringColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    StringColumnConverterPtr converter = std::make_shared<StringColumnConverter>(columnName, index);
    return converter;
}

}  // namespace dtp
