#include "NAColumnConverter.h"

namespace dtp {

NAColumnConverter::NAColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

void NAColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_NA);
}

NAColumnConverterPtr NAColumnConverter::loadInstance(const nlohmann::json& json) {
    return loadAs<NAColumnConverter>(json);
}

ColumnType NAColumnConverter::cellType() const {
    return NAColumn;
}

}  // namespace dtp
