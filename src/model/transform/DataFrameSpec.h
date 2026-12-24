#ifndef DTP_DATAFRAMESPEC_H
#define DTP_DATAFRAMESPEC_H
#include "FieldSpec.h"
#include "core/Id.h"

#include <memory>
#include <string>
#include <vector>

namespace dtp {

class DataFrame;
class DataFrameMetadata;

/**
 * Design time definition of a dataframe, used for generating trasnforms
 */
class DataFrameSpec {
    Id _id;
    std::string _name;
    std::vector<FieldSpecPtr> _fields;
    
   public:
    DataFrameSpec(const std::string& name);

    DataFrameSpec(const Id& id, const std::string& name);

    ~DataFrameSpec() = default;

    void appendField(const FieldSpecPtr& field);

    void insertField(size32 index, const FieldSpecPtr& field);

    void removeField(size32 index);

    void removeField(const Id& id);

    const FieldSpecPtr& getField(size32 index) const;

    const FieldSpecPtr& getField(const Id& fieldId) const;

    void clearFields();

    size32 getPosition(const Id& id) const;

    size32 size() const;

    // in order
    const std::vector<FieldSpecPtr>& fields() const;

    std::vector<std::string> fieldNames() const;

    DataFrameSpec(const DataFrameSpec& other);

    DataFrameSpec(DataFrameSpec&& other) noexcept;

    DataFrameSpec& operator=(const DataFrameSpec& other);

    DataFrameSpec& operator=(DataFrameSpec&& other) noexcept;

    const Id& id() const;

    const std::string& name() const;
};

using DataFrameSpecPtr = std::shared_ptr<DataFrameSpec>;

// spec with a new FieldSpec for each column of frame
DataFrameSpec makeDataFrameSpec(const std::shared_ptr<DataFrame>& frame);

// metadata with the column types of spec, for a comma-delimited file with a header.
// Not marked ready: the caller does that once the file is loaded
std::shared_ptr<DataFrameMetadata> makeDataFrameMetadata(const DataFrameSpec& spec);

}  // namespace dtp

#endif
