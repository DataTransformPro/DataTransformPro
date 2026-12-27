#ifndef DTP_NACOLUMNCONVERTER_H
#define DTP_NACOLUMNCONVERTER_H
#include "ColumnConverter.h"

namespace dtp {

class NAColumnConverter;
using NAColumnConverterPtr = std::shared_ptr<NAColumnConverter>;

class NAColumnConverter : public ColumnConverter {
   public:
    static constexpr std::string_view CONVERTER_NA = "NA";

    NAColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~NAColumnConverter() override = default;

    void save(nlohmann::ordered_json& json) const override;

    static NAColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override;

    NAColumnConverter(const NAColumnConverter&) = delete;

    NAColumnConverter(NAColumnConverter&&) = delete;

    NAColumnConverter& operator=(const NAColumnConverter&) = delete;

    NAColumnConverter& operator=(NAColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
