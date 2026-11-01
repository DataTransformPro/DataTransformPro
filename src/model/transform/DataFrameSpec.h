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
    std::vector<FieldSpecsPtr> _fields;
    
   public:
    DataFrameSpec(const std::string& name);

    DataFrameSpec(const Id& id, const std::string& name);

    ~DataFrameSpec() = default;

    void appendField(const FieldSpecsPtr& field);

    void insertField(size32 index, const FieldSpecsPtr& field);

    void removeField(size32 index);

    void removeField(const Id& id);

    const FieldSpecsPtr& getField(size32 index) const;

    const FieldSpecsPtr& getField(const Id& fieldId) const;

    void clearFields();

    size32 getPosition(const Id& id) const;

    size32 size() const;

    // in order
    const std::vector<FieldSpecsPtr>& fields() const;

    std::vector<std::string> fieldNames() const;

    DataFrameSpec(const DataFrameSpec& other);

    DataFrameSpec(DataFrameSpec&& other) noexcept;

    DataFrameSpec& operator=(const DataFrameSpec& other);

    DataFrameSpec& operator=(DataFrameSpec&& other) noexcept;

    const Id& id() const;

    const std::string& name() const;
};

}  // namespace dtp

#endif
