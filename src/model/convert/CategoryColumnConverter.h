#ifndef DTP_CATEGORYCOLUMNCONVERTER_H
#define DTP_CATEGORYCOLUMNCONVERTER_H
#include "ColumnConverter.h"
#include "ConvertValue.h"
#include "model/dataframe/Category.h"

namespace dtp {

class CategoryColumnConverter;
using CategoryColumnConverterPtr = std::shared_ptr<CategoryColumnConverter>;

class CategoryColumnConverter : public ColumnConverter {
    CategoryPtr _category;
    ConvertValue<size32> _value;

   public:
    CategoryColumnConverter(const std::string& columnName, unsigned columnIndex);

    ~CategoryColumnConverter() override = default;

    const ConvertValue<size32>& transformCell(const char* input, size_t len);

    const ConvertValue<size32>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    static CategoryColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override;

    CategoryPtr category() const;

    CategoryColumnConverter(const CategoryColumnConverter&) = delete;

    CategoryColumnConverter(CategoryColumnConverter&&) = delete;

    CategoryColumnConverter& operator=(const CategoryColumnConverter&) = delete;

    CategoryColumnConverter& operator=(CategoryColumnConverter&&) = delete;

    static constexpr std::string_view CONVERTER_CATEGORY = "category";
};

}  // namespace dtp

#endif
