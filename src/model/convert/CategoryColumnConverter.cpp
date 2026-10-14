#include "CategoryColumnConverter.h"

namespace dtp {

CategoryColumnConverter::CategoryColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
    _category = std::make_shared<Category>(columnName);
}

// adds the cell as a category label; empty input yields NA
const ConvertValue<size32>& CategoryColumnConverter::transformCell(const char* input, size_t len) {
    if (len > 0)
        _value.setValue(_category->addLabel(std::string_view(input, len)));
    else
        _value.setNA();

    return _value;
}

// adds the cell as a category label; empty input yields NA
const ConvertValue<size32>& CategoryColumnConverter::transformCell(const std::string& input) {
    if (!input.empty())
        _value.setValue(_category->addLabel(input));
    else
        _value.setNA();

    return _value;
}

// do not save category itself
void CategoryColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_CATEGORY);
}

CategoryColumnConverterPtr CategoryColumnConverter::loadInstance(const nlohmann::json& json) {
    return loadAs<CategoryColumnConverter>(json);
}

ColumnType CategoryColumnConverter::cellType() const {
    return categoryColumn;
}

CategoryPtr CategoryColumnConverter::category() const {
    return _category;
}

}  // namespace dtp
