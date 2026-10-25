#ifndef DTP_DATAFRAMESPEC_H
#define DTP_DATAFRAMESPEC_H
#include "core/Id.h"

#include <string>

namespace dtp {

/**
 * Design time definition of a dataframe, used for generating trasnforms
 */
class DataFrameSpec {
    Id _id;
    std::string _name;

   public:
    explicit DataFrameSpec(const std::string& name);

    DataFrameSpec(const Id& id, const std::string& name);

    ~DataFrameSpec() = default;

    DataFrameSpec(const DataFrameSpec&) = delete;

    DataFrameSpec(DataFrameSpec&&) = delete;

    DataFrameSpec& operator=(const DataFrameSpec&) = delete;

    DataFrameSpec& operator=(DataFrameSpec&&) = delete;

    const Id& id() const;

    const std::string& name() const;
};

}  // namespace dtp

#endif
