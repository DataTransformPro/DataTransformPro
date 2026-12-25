#ifndef DTP_BOOLEANCOLUMNCONVERTER_H
#define DTP_BOOLEANCOLUMNCONVERTER_H
#include "ColumnConverter.h"
#include "ConvertValue.h"

namespace dtp {

class BooleanColumnConverter;
using BooleanColumnConverterPtr = std::shared_ptr<BooleanColumnConverter>;

class BooleanColumnConverter : public ColumnConverter {
    ConvertValue<bool> _value;

   public:
    BooleanColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~BooleanColumnConverter() override = default;

    const ConvertValue<bool>& transformCell(const char* input);

    const ConvertValue<bool>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    static BooleanColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override;

    static constexpr std::string_view CONVERTER_BOOLEAN = "boolean";

    BooleanColumnConverter(const BooleanColumnConverter&) = delete;
    BooleanColumnConverter(BooleanColumnConverter&&) = delete;
    BooleanColumnConverter& operator=(const BooleanColumnConverter&) = delete;
    BooleanColumnConverter& operator=(BooleanColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
