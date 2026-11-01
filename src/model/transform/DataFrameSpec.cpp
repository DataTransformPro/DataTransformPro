#include "DataFrameSpec.h"

#include <algorithm>
#include <stdexcept>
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

const FieldSpecsPtr& DataFrameSpec::getField(size32 index) const {
    if (index >= _fields.size()) {
        throw std::out_of_range("FieldSpec index out of range");
    }
    return _fields.at(index);
}

const FieldSpecsPtr& DataFrameSpec::getField(const Id& fieldId) const {
    const auto it = std::ranges::find(_fields, fieldId, &FieldSpec::id);
    if (it == _fields.end()) {
        throw std::out_of_range("FieldSpec id not found: " + fieldId);
    }
    return *it;
}

size32 DataFrameSpec::size() const {
    return _fields.size();
}

/**
 *
 * @param id
 * @return index of given field, 0-based
 */
size32 DataFrameSpec::getPosition(const Id& id) const {
    const auto it = std::ranges::find(_fields, id, &FieldSpec::id);
    if (it == _fields.end()) {
        throw std::out_of_range("FieldSpec id not found: " + id);
    }
    return static_cast<size32>(std::distance(_fields.begin(), it));
}

void DataFrameSpec::appendField(const FieldSpecsPtr& field) {
    _fields.push_back(field);
}

void DataFrameSpec::insertField(size32 index, const FieldSpecsPtr& field) {
    if (index > _fields.size()) {
        return;
    }
    _fields.insert(_fields.begin() + index, field);
}

void DataFrameSpec::removeField(size32 index) {
    if (index >= _fields.size()) {
        return;
    }
    _fields.erase(_fields.begin() + index);
}

void DataFrameSpec::removeField(const Id& id) {
    std::erase_if(_fields, [id](const auto& item) { return item->id() == id; });
}

void DataFrameSpec::clearFields() {
    _fields.clear();
}

const std::vector<FieldSpecsPtr>& DataFrameSpec::fields() const {
    return _fields;
}

std::vector<std::string> DataFrameSpec::fieldNames() const {
    std::vector<std::string> names;

    for (FieldSpecsPtr field : _fields) {
        names.push_back(field->name());
    }
    return names;
}
}  // namespace dtp
