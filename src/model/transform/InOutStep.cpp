#include "InOutStep.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace dtp {

namespace {
// throws std::out_of_range if no field has the name
const FieldSpecsPtr& firstByName(const DataFrameSpec& spec, const std::string& name) {
    const auto& fields = spec.fields();
    const auto it = std::ranges::find(fields, name, &FieldSpec::name);
    if (it == fields.end()) {
        throw std::out_of_range("FieldSpec name not found: " + name);
    }
    return *it;
}

std::vector<FieldSpecsPtr> allByName(const DataFrameSpec& spec, const std::string& name) {
    std::vector<FieldSpecsPtr> result;
    std::ranges::copy_if(spec.fields(), std::back_inserter(result), [&name](const FieldSpecsPtr& field) { return field->name() == name; });
    return result;
}
}  // namespace

/**
 * each call makes new FieldSpecs, so 2 specs made from the same frame have different field ids
 *
 * @throws std::invalid_argument if frame is null or has no metadata
 */
DataFrameSpec makeDataFrameSpec(const DataFramePtr& frame) {
    if (frame == nullptr) {
        throw std::invalid_argument("makeDataFrameSpec requires a valid Dataframe");
    }
    if (!frame->metadata()) {
        throw std::invalid_argument("makeDataFrameSpec needs a dataframe with valid metadata");
    }
    DataFrameSpec spec(frame->name());
    for (size32 col = 0; col < frame->columnCount(); ++col) {
        spec.appendField(std::make_shared<FieldSpec>(frame->columnName(col), frame->metadata()->columnType(col)));
    }
    return spec;
}

InOutStep::InOutStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output)
    : FunctionStep(name), _input(input), _output(output) {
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
