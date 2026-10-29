#include "InOutStep.h"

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
            FieldSpec field(name, df->metadata()->columnType(col));
            spec.appendField(field);
        }
        else {
            throw std::invalid_argument("InOutStep::addFields needs a dataframe with valid metadata");
        }
    }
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
