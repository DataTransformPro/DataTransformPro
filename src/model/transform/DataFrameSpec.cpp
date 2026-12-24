#include "DataFrameSpec.h"

#include "io/Directory.h"
#include "model/dataframe/DataFrame.h"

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

const FieldSpecPtr& DataFrameSpec::getField(size32 index) const {
    if (index >= _fields.size()) {
        throw std::out_of_range("FieldSpec index out of range");
    }
    return _fields.at(index);
}

const FieldSpecPtr& DataFrameSpec::getField(const Id& fieldId) const {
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

void DataFrameSpec::appendField(const FieldSpecPtr& field) {
    _fields.push_back(field);
}

void DataFrameSpec::insertField(size32 index, const FieldSpecPtr& field) {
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

const std::vector<FieldSpecPtr>& DataFrameSpec::fields() const {
    return _fields;
}

std::vector<std::string> DataFrameSpec::fieldNames() const {
    std::vector<std::string> names;

    for (FieldSpecPtr field : _fields) {
        names.push_back(field->name());
    }
    return names;
}

/**
 * each call makes new FieldSpecs, so 2 specs made from the same frame have different field ids
 *
 * @throws std::invalid_argument if frame is null, has no metadata or is not loaded
 */
DataFrameSpec makeDataFrameSpec(const DataFramePtr& frame) {
    if (frame == nullptr) {
        throw std::invalid_argument("makeDataFrameSpec requires a valid Dataframe");
    }
    if (!frame->metadata()) {
        throw std::invalid_argument("makeDataFrameSpec needs a dataframe with valid metadata");
    }
    if (!frame->isLoaded()) {
        throw std::invalid_argument("makeDataFrameSpec needs a loaded dataframe");
    }
    DataFrameSpec spec(frame->name());
    for (size32 col = 0; col < frame->columnCount(); ++col) {
        spec.appendField(std::make_shared<FieldSpec>(frame->columnName(col), frame->metadata()->columnType(col)));
    }
    return spec;
}

DataFrameMetadataPtr makeDataFrameMetadata(const DataFrameSpec& spec) {
    const DataFrameMetadataPtr metadata = std::make_shared<DataFrameMetadata>(spec.size());
    metadata->setDelimiter(std::string(1, DELIM_COMMA));
    for (size32 col = 0; col < spec.size(); ++col) {
        metadata->setColumnType(col, spec.getField(col)->type());
    }
    return metadata;
}

}  // namespace dtp
