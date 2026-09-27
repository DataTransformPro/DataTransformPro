#include "BooleanColumnConverter.h"

#include "core/Global.h"
#include "core/StrUtil.h"

namespace dtp {

BooleanColumnConverter::BooleanColumnConverter(const std::string& columnName, unsigned columnIndex) : ColumnConverter(columnName, columnIndex) {
}

static ConvertValue<bool> classify(std::string_view input) {
    static constexpr std::string_view TRUTHY[] = {"true", "t", "yes", "y", "1"};
    static constexpr std::string_view FALSY[] = {"false", "f", "no", "n", "0"};

    ConvertValue<bool> value;  // NA
    for (const std::string_view& token : TRUTHY) {
        if (strutil::equalsIgnoreCase(input, token)) {
            value.setValue(true);
            return value;
        }
    }
    for (const std::string_view& token : FALSY) {
        if (strutil::equalsIgnoreCase(input, token)) {
            value.setValue(false);
            return value;
        }
    }
    return value;
}

// earlier version used a lower level state based approach which was messier but may
// be faster - revisit if profiling shows this impl to be an issue
const ConvertValue<bool>& BooleanColumnConverter::transformCell(const std::string& input) {
    _value = classify(input);
    return _value;
}

const ConvertValue<bool>& BooleanColumnConverter::transformCell(const char* input) {
    if (input == nullptr) {
        _value.setNA();
        return _value;
    }
    _value = classify(input);
    return _value;
}

void BooleanColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_BOOLEAN);
}

BooleanColumnConverterPtr BooleanColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    BooleanColumnConverterPtr converter = std::make_shared<BooleanColumnConverter>(columnName, index);
    return converter;
}

ColumnType BooleanColumnConverter::cellType() const {
    return booleanColumn;
}

}  // namespace dtp
