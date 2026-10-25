#include "DataFrameSpec.h"

#include <utility>

namespace dtp {

DataFrameSpec::DataFrameSpec(const std::string& name) : _id(generateId("dfs")), _name(name) {
}

DataFrameSpec::DataFrameSpec(const Id& id, const std::string& name) : _id(id), _name(name) {
}

DataFrameSpec::DataFrameSpec(const DataFrameSpec& other) : _id(other._id), _name(other._name), _fields(other._fields) {
}

DataFrameSpec::DataFrameSpec(DataFrameSpec&& other) noexcept
    : _id(std::move(other._id)), _name(std::move(other._name)), _fields(std::move(other._fields)) {
}

DataFrameSpec& DataFrameSpec::operator=(const DataFrameSpec& other) {
    if (this == &other) {
        return *this;
    }
    _id = other._id;
    _name = other._name;
    _fields = other._fields;
    return *this;
}

DataFrameSpec& DataFrameSpec::operator=(DataFrameSpec&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    _id = std::move(other._id);
    _name = std::move(other._name);
    _fields = std::move(other._fields);
    return *this;
}

const Id& DataFrameSpec::id() const {
    return _id;
}

const std::string& DataFrameSpec::name() const {
    return _name;
}

const std::vector<FieldSpec>& DataFrameSpec::fields() const {
    return _fields;
}

void DataFrameSpec::appendField(const FieldSpec& field) {
    _fields.push_back(field);
}

void DataFrameSpec::insertField(size32 index, const FieldSpec& field) {
    _fields.insert(_fields.begin() + index, field);
}

void DataFrameSpec::removeField(size32 index) {
    _fields.erase(_fields.begin() + index);
}

void DataFrameSpec::removeField(const Id& id) {
    std::erase_if(_fields, [id](const auto& item) { return item.id() == id; });
}

void DataFrameSpec::clearFields() {
    _fields.clear();
}

}  // namespace dtp
