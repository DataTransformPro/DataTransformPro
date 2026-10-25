#ifndef DTP_DATAFRAMESPEC_H
#define DTP_DATAFRAMESPEC_H
#include "FieldSpec.h"
#include "core/Id.h"

#include <string>
#include <vector>

namespace dtp {

/**
 * Design time definition of a dataframe, used for generating trasnforms
 */
class DataFrameSpec {
    Id _id;
    std::string _name;
    std::vector<FieldSpec> _fields;
    
   public:
    DataFrameSpec(const std::string& name);

    DataFrameSpec(const Id& id, const std::string& name);

    ~DataFrameSpec() = default;

    void appendField(const FieldSpec& field);

    void insertField(size32 index, const FieldSpec& field);

    void removeField(size32 index);

    void removeField(const Id& id);

    void clearFields();

    DataFrameSpec(const DataFrameSpec& other);

    DataFrameSpec(DataFrameSpec&& other) noexcept;

    DataFrameSpec& operator=(const DataFrameSpec& other);

    DataFrameSpec& operator=(DataFrameSpec&& other) noexcept;

    const Id& id() const;

    const std::string& name() const;

    const std::vector<FieldSpec>& fields() const;
};

}  // namespace dtp

#endif
