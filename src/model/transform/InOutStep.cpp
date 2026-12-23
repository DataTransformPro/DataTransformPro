#include "InOutStep.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace dtp {

namespace {
// throws std::out_of_range if no field has the name
const FieldSpecPtr& firstByName(const DataFrameSpec& spec, const std::string& name) {
    const auto& fields = spec.fields();
    const auto it = std::ranges::find(fields, name, &FieldSpec::name);
    if (it == fields.end()) {
        throw std::out_of_range("FieldSpec name not found: " + name);
    }
    return *it;
}

std::vector<FieldSpecPtr> allByName(const DataFrameSpec& spec, const std::string& name) {
    std::vector<FieldSpecPtr> result;
    std::ranges::copy_if(spec.fields(), std::back_inserter(result), [&name](const FieldSpecPtr& field) { return field->name() == name; });
    return result;
}
}  // namespace

InOutStep::InOutStep(const std::string& name, PipelinePtr pipeline, const DataFrameSpec& input, const DataFrameSpec& output)
    : FunctionStep(name, std::move(pipeline)), _input(input), _output(output) {
}

/**
 * Allows 1+ fields with same name - the csv could have that
 * @param field
 */
void InOutStep::addInputField(const FieldSpecPtr& field) {
    _input.appendField(field);
}

/**
 * Allows 1+ fields with same name - the csv could have that
 * @param field
 */
void InOutStep::addOutputField(const FieldSpecPtr& field) {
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

const FieldSpecPtr& InOutStep::inputField(size32 index) const {
    return _input.getField(index);
}

const FieldSpecPtr& InOutStep::outputField(size32 index) const {
    return _output.getField(index);
}

/**
 * @param name
 * @return first match if multiple names exist
 */
const FieldSpecPtr& InOutStep::inputField(const std::string& name) const {
    return firstByName(_input, name);
}

/**
 * @param name
 * @return first match if multiple names exist
 */
const FieldSpecPtr& InOutStep::outputField(const std::string& name) const {
    return firstByName(_output, name);
}

/**
 *
 * @param name
 * @return all matches
 */
std::vector<FieldSpecPtr> InOutStep::inputFields(const std::string& name) const {
    return allByName(_input, name);
}

std::vector<FieldSpecPtr> InOutStep::outputFields(const std::string& name) const {
    return allByName(_output, name);
}
}  // namespace dtp
