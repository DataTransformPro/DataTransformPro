#include "InOutStep.h"

namespace dtp {

InOutStep::InOutStep(const std::string& name) : TransformStep(name), _input(DataFrameSpec("input")), _output(DataFrameSpec("output")) {
}

void InOutStep::addInputField(const FieldSpec& field) {
    _input.appendField(field);
}

void InOutStep::addOutputField(const FieldSpec& field) {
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
}  // namespace dtp
