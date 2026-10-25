#include "FieldSpec.h"

namespace dtp {

FieldSpec::FieldSpec(const std::string& name, size32 index, ColumnType type)
    : _id(generateId("fs")), _name(name), _index(index), _type(type) {
}

FieldSpec::FieldSpec(const Id& id, const std::string& name, size32 index, ColumnType type)
    : _id(id), _name(name), _index(index), _type(type) {
}

const Id& FieldSpec::id() const {
    return _id;
}

const std::string& FieldSpec::name() const {
    return _name;
}

size32 FieldSpec::index() const {
    return _index;
}

ColumnType FieldSpec::type() const {
    return _type;
}

}  // namespace dtp
