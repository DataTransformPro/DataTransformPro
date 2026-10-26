#include "FieldSpec.h"

#include <utility>

namespace dtp {

FieldSpec::FieldSpec(const std::string& name, ColumnType type) : _id(generateId("fs")), _name(name), _type(type) {
}

FieldSpec::FieldSpec(const Id& id, const std::string& name, ColumnType type) : _id(id), _name(name), _type(type) {
}

FieldSpec::FieldSpec(const FieldSpec& other) : _id(other._id), _name(other._name), _type(other._type) {
}

FieldSpec::FieldSpec(FieldSpec&& other) noexcept : _id(std::move(other._id)), _name(std::move(other._name)), _type(other._type) {
}

FieldSpec& FieldSpec::operator=(const FieldSpec& other) {
    if (this == &other) {
        return *this;
    }
    _id = other._id;
    _name = other._name;
    _type = other._type;
    return *this;
}

FieldSpec& FieldSpec::operator=(FieldSpec&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    _id = std::move(other._id);
    _name = std::move(other._name);
    _type = other._type;
    return *this;
}

const Id& FieldSpec::id() const {
    return _id;
}

const std::string& FieldSpec::name() const {
    return _name;
}

ColumnType FieldSpec::type() const {
    return _type;
}

}  // namespace dtp
