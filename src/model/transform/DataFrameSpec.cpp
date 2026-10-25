#include "DataFrameSpec.h"

namespace dtp {

DataFrameSpec::DataFrameSpec(const std::string& name) : _id(generateId("dfs")), _name(name) {
}

DataFrameSpec::DataFrameSpec(const Id& id, const std::string& name) : _id(id), _name(name) {
}

const Id& DataFrameSpec::id() const {
    return _id;
}

const std::string& DataFrameSpec::name() const {
    return _name;
}

}  // namespace dtp
