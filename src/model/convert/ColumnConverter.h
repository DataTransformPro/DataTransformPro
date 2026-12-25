#ifndef DTP_COLUMNTRANSFORM_H
#define DTP_COLUMNTRANSFORM_H
#include "model/dataframe/Column.h"

#include <memory>
#include <string>

#include <nlohmann/json.hpp>

namespace dtp {

inline constexpr std::string_view CONVERTER_TYPE = "converter";

class ColumnConverter;

using ColumnConverterPtr = std::shared_ptr<ColumnConverter>;

/** interface for all column transforms.
 * Current use case is workspace loading and fixing Dataframes
 **/
class ColumnConverter {
   protected:
    std::string _columnName;
    unsigned _columnIndex;

    // the json entries every converter shares: converter type, column index and column name
    void saveCommon(nlohmann::ordered_json& json, std::string_view type) const;

    struct Common {
        std::string columnName;
        unsigned columnIndex;
    };

    // throws nlohmann::json::exception if an entry is missing
    static Common loadCommon(const nlohmann::json& json);

    // loadInstance() body for converters whose json holds only the common entries
    template <class T>
    static std::shared_ptr<T> loadAs(const nlohmann::json& json) {
        const auto [columnName, index] = loadCommon(json);
        return std::make_shared<T>(columnName, index);
    }

   public:
    ColumnConverter(const std::string& columnName, unsigned columnIndex);
    virtual ~ColumnConverter() = default;

    const std::string& columnName() const;

    unsigned columnIndex() const;

    virtual void save(nlohmann::ordered_json& json) const = 0;

    static ColumnConverterPtr load(const nlohmann::json& json);

    virtual ColumnType cellType() const = 0;

    static constexpr std::string_view CONVERTER_COLUMN_INDEX = "columnIndex";
    static constexpr std::string_view CONVERTER_COLUMN_NAME = "columnName";

    ColumnConverter(const ColumnConverter&) = delete;
    ColumnConverter(ColumnConverter&&) = delete;
    ColumnConverter& operator=(const ColumnConverter&) = delete;
    ColumnConverter& operator=(ColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
