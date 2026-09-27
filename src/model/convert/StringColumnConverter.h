#ifndef DTP_STRINGCOLUMNCONVERTER_H
#define DTP_STRINGCOLUMNCONVERTER_H
#include <string>
#include <nlohmann/json_fwd.hpp>

#include "ColumnConverter.h"
#include "ConvertValue.h"

namespace dtp {

class StringColumnConverter;
using StringColumnConverterPtr = std::shared_ptr<StringColumnConverter>;

// TODO This class seems superfluous.....
class StringColumnConverter : public ColumnConverter {
    ConvertValue<std::string> _value;

   public:
    StringColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~StringColumnConverter() override = default;

    const ConvertValue<std::string>& transformCell(const char* input, size_t len);

    const ConvertValue<std::string>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    ColumnType cellType() const override;

    static StringColumnConverterPtr loadInstance(const nlohmann::json& json);

    static constexpr const char* CONVERTER_STRING = "string";

    StringColumnConverter(const StringColumnConverter&) = delete;

    StringColumnConverter(StringColumnConverter&&) = delete;

    StringColumnConverter& operator=(const StringColumnConverter&) = delete;

    StringColumnConverter& operator=(StringColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
