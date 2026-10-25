#include "FieldSpec.h"

#include <utility>

namespace dtp {

FieldSpec::FieldSpec(const std::string& name, size32 index, ColumnType type)
    : _id(generateId("fs")), _name(name), _index(index), _type(type) {
}

FieldSpec::FieldSpec(const Id& id, const std::string& name, size32 index, ColumnType type)
    : _id(id), _name(name), _index(index), _type(type) {
}

FieldSpec::FieldSpec(const FieldSpec& other)
    : _id(other._id), _name(other._name), _index(other._index), _type(other._type) {
}

FieldSpec::FieldSpec(FieldSpec&& other) noexcept
    : _id(std::move(other._id)), _name(std::move(other._name)), _index(other._index), _type(other._type) {
}

FieldSpec& FieldSpec::operator=(const FieldSpec& other) {
    if (this == &other) {
        return *this;
    }
    _id = other._id;
    _name = other._name;
    _index = other._index;
    _type = other._type;
    return *this;
}

FieldSpec& FieldSpec::operator=(FieldSpec&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    _id = std::move(other._id);
    _name = std::move(other._name);
    _index = other._index;
    _type = other._type;
    return *this;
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
