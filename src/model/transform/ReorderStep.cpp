#include "ReorderStep.h"

#include <algorithm>
#include <iostream>
#include <numeric>

namespace dtp {

namespace {

// field name at pos, or "?" if pos is out of range
std::string fieldName(const DataFrameSpec& spec, size32 pos) {
    return pos < spec.size() ? spec.getField(pos)->name() : std::string("?");
}

void printFields(std::ostream& out, const char* title, const DataFrameSpec& spec) {
    out << "  " << title << " '" << spec.name() << "' (" << spec.size() << " fields)\n";
    for (size32 i = 0; i < spec.size(); ++i) {
        const FieldSpecPtr& field = spec.getField(i);
        out << "    " << i << ": " << field->name() << " [" << columnTypeToString(field->type()) << "] id=" << field->id() << "\n";
    }
}

}  // namespace

void ReorderStep::debugPrint() const {
    std::ostream& out = std::cout;
    out << "ReorderStep '" << name() << "' id=" << id() << "\n";
    printFields(out, "input", _input);
    printFields(out, "output", _output);

    out << "  order (" << _order.size() << ")\n";
    for (size32 i = 0; i < _order.size(); ++i) {
        out << "    " << _order[i] << " " << fieldName(_input, _order[i]) << " -> " << i << " " << fieldName(_output, i) << "\n";
    }
    out.flush();
}

/**
 * each output field starts by reading the input field at the same position
 */
ReorderStep::ReorderStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output) : InOutStep(name, input, output) {
    _order.resize(_output.size());
    std::iota(_order.begin(), _order.end(), 0);
}

/**
 * @param id  output field
 * @param newPosition field's new position
 */
void ReorderStep::moveField(const Id& id, size32 newPosition) {
    if (newPosition >= _output.size()) {
        return;
    }
    const FieldSpecPtr f = _output.getField(id);
    const size32 oldPos = _output.getPosition(f->id());
    if (oldPos == newPosition) {
        return;
    }
    _output.removeField(oldPos);
    _output.insertField(newPosition, f);

    const size32 inputPosition = _order[oldPos];
    _order.erase(_order.begin() + oldPos);
    _order.insert(_order.begin() + newPosition, inputPosition);
}

const std::vector<size32>& ReorderStep::inputPositions() const {
    return _order;
}

void ReorderStep::addOutputField(const FieldSpecPtr& field) {
    InOutStep::addOutputField(field);
    _order.push_back(static_cast<size32>(_order.size()));
}

/**
 * later input positions shift down by one
 */
void ReorderStep::removeInputField(const Id& id) {
    const auto& fields = _input.fields();
    const auto it = std::ranges::find(fields, id, &FieldSpec::id);
    if (it == fields.end()) {
        return;
    }
    const auto position = static_cast<size32>(std::distance(fields.begin(), it));
    InOutStep::removeInputField(id);

    // walk backwards so removing an output field does not move the ones still to check
    for (size32 i = _order.size(); i-- > 0;) {
        if (_order[i] == position) {
            _output.removeField(i);
            _order.erase(_order.begin() + i);
        } else if (_order[i] > position) {
            _order[i]--;
        }
    }
}

void ReorderStep::removeOutputField(const Id& id) {
    const auto& fields = _output.fields();
    const auto it = std::ranges::find(fields, id, &FieldSpec::id);
    if (it == fields.end()) {
        return;
    }
    const auto position = std::distance(fields.begin(), it);
    InOutStep::removeOutputField(id);
    _order.erase(_order.begin() + position);
}

void ReorderStep::clearInputFields() {
    InOutStep::clearInputFields();
    clearOutputFields();
}

void ReorderStep::clearOutputFields() {
    InOutStep::clearOutputFields();
    _order.clear();
}

/**
 * fails if an input position is beyond the end of inputRow
 *
 * @param inputRow values in input field order
 * @param outputRow resized to the output field count
 */
TransformResultPtr ReorderStep::execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) {
    // a result is allocated only on failure, so a successful row costs no allocation
    const auto failure = [this](std::string message) {
        TransformResultPtr result = std::make_shared<TransformResult>();
        result->stepId = id();
        result->stepName = name();
        result->message = std::move(message);
        return result;
    };

    outputRow.resize(_order.size());
    for (size32 i = 0; i < _order.size(); i++) {
        if (_order[i] >= inputRow.size()) {
            return failure("Input index " + std::to_string(_order[i]) + " is beyond row size " + std::to_string(inputRow.size()));
        }
        outputRow[i].assign(inputRow[_order[i]]);
    }

    return nullptr;
}
}  // namespace dtp
