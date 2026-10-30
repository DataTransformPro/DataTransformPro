#include "InOutStep.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace dtp {

namespace {
// runs in the member init list, so the null check must happen before the dereference
std::string dataFrameName(const DataFramePtr& frame, const std::string& role) {
    if (frame == nullptr) {
        throw std::invalid_argument("InOutStep requires a valid " + role + " Dataframe");
    }
    return frame->name();
}

// throws std::out_of_range if no field has the name
const FieldSpecsPtr& firstByName(const DataFrameSpec& spec, const std::string& name) {
    const auto& fields = spec.getFields();
    const auto it = std::ranges::find(fields, name, &FieldSpec::name);
    if (it == fields.end()) {
        throw std::out_of_range("FieldSpec name not found: " + name);
    }
    return *it;
}

std::vector<FieldSpecsPtr> allByName(const DataFrameSpec& spec, const std::string& name) {
    std::vector<FieldSpecsPtr> result;
    std::ranges::copy_if(spec.getFields(), std::back_inserter(result), [&name](const FieldSpecsPtr& field) { return field->name() == name; });
    return result;
}
}  // namespace

InOutStep::InOutStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output)
    : TransformStep(name), _input(DataFrameSpec(dataFrameName(input, "input"))), _output(DataFrameSpec(dataFrameName(output, "output"))) {

    addFields(input, _input);
    addFields(output, _output);
}

void InOutStep::addFields(const DataFramePtr& df, DataFrameSpec& spec) {

    for (size32 col = 0; col < df->columnCount(); ++col) {
        const std::string& name = df->columnName(col);
        if (df->metadata()) {
            spec.appendField(std::make_shared<FieldSpec>(name, df->metadata()->columnType(col)));
        }
        else {
            throw std::invalid_argument("InOutStep::addFields needs a dataframe with valid metadata");
        }
    }
}

/**
 * Allows 1+ fields with same name - the csv could have that
 * @param field
 */
void InOutStep::addInputField(const FieldSpecsPtr& field) {
    _input.appendField(field);
}

/**
 * Allows 1+ fields with same name - the csv could have that
 * @param field
 */
void InOutStep::addOutputField(const FieldSpecsPtr& field) {
    _output.appendField(field);
}

void InOutStep::removeInputField(const Id& id) {
    _input.removeField(id);
}

void InOutStep::removeOutputField(const Id& id) {
    _output.removeField(id);
}

size32 InOutStep::inputSize() const {
    return _input.size();
}

size32 InOutStep::outputSize() const {
    return _output.size();
}

void InOutStep::clearInputFields() {
    _input.clearFields();
}

void InOutStep::clearOutputFields() {
    _output.clearFields();
}

const DataFrameSpec& InOutStep::inputFields() const {
    return _input;
}

const DataFrameSpec& InOutStep::outputFields() const {
    return _output;
}

const FieldSpecsPtr& InOutStep::inputField(size32 index) const {
    return _input.getField(index);
}

const FieldSpecsPtr& InOutStep::outputField(size32 index) const {
    return _output.getField(index);
}

/**
 * @param name
 * @return first match if multiple names exist
 */
const FieldSpecsPtr& InOutStep::inputField(const std::string& name) const {
    return firstByName(_input, name);
}

/**
 * @param name
 * @return first match if multiple names exist
 */
const FieldSpecsPtr& InOutStep::outputField(const std::string& name) const {
    return firstByName(_output, name);
}

/**
 *
 * @param name
 * @return all matches
 */
std::vector<FieldSpecsPtr> InOutStep::inputFields(const std::string& name) const {
    return allByName(_input, name);
}

std::vector<FieldSpecsPtr> InOutStep::outputFields(const std::string& name) const {
    return allByName(_output, name);
}
}  // namespace dtp
