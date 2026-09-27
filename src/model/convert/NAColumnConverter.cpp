#include "NAColumnConverter.h"

namespace dtp {

NAColumnConverter::NAColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex){
}

void NAColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_NA);
}

NAColumnConverterPtr NAColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    NAColumnConverterPtr converter = std::make_shared<NAColumnConverter>(columnName, index);
    return converter;
}

ColumnType NAColumnConverter::cellType() const {
    if (_value.isNA) return NAColumn;
    return characterColumn;
}

}  // namespace dtp
