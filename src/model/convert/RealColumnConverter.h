#ifndef DTP_REALCOLUMNCONVERTER_H
#define DTP_REALCOLUMNCONVERTER_H
#include <string>
#include <nlohmann/json_fwd.hpp>

#include "ColumnConverter.h"
#include "ConvertValue.h"

namespace dtp {

class RealColumnConverter;
using RealColumnConverterPtr = std::shared_ptr<RealColumnConverter>;

class RealColumnConverter : public ColumnConverter {
    ConvertValue<double> _value;

   public:
    static constexpr std::string_view CONVERTER_REAL = "real";

    RealColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~RealColumnConverter() override = default;

    const ConvertValue<double>& transformCell(const char* input, size_t len);

    const ConvertValue<double>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    static RealColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override;

    RealColumnConverter(const RealColumnConverter&) = delete;

    RealColumnConverter(RealColumnConverter&&) = delete;

    RealColumnConverter& operator=(const RealColumnConverter&) = delete;

    RealColumnConverter& operator=(RealColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
