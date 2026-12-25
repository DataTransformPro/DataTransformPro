#ifndef DTP_INTEGERCOLUMNCONVERTER_H
#define DTP_INTEGERCOLUMNCONVERTER_H
#include <cstdint>

#include "ColumnConverter.h"
#include "ConvertValue.h"

namespace dtp {

class IntegerColumnConverter;
using IntegerColumnConverterPtr = std::shared_ptr<IntegerColumnConverter>;

// mathematics definition of integer - not a real numbner
class IntegerColumnConverter : public ColumnConverter {
    ConvertValue<std::int64_t> _value;

   public:
    IntegerColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~IntegerColumnConverter() override = default;

    const ConvertValue<std::int64_t>& transformCell(const char* input, size_t len);

    const ConvertValue<std::int64_t>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    static IntegerColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override;

    static constexpr std::string_view CONVERTER_INTEGER = "integer";

    IntegerColumnConverter(const IntegerColumnConverter&) = delete;

    IntegerColumnConverter(IntegerColumnConverter&&) = delete;

    IntegerColumnConverter& operator=(const IntegerColumnConverter&) = delete;

    IntegerColumnConverter& operator=(IntegerColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
