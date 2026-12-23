#include "MapStep.h"

#include "NumericFunction.h"
#include "StringFunction.h"
#include "core/StrUtil.h"

#include <algorithm>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>

namespace dtp {

namespace {

// position of the field with id, or empty if spec has no such field
std::optional<size32> findPosition(const DataFrameSpec& spec, const Id& id) {
    const auto& fields = spec.fields();
    const auto it = std::ranges::find(fields, id, &FieldSpec::id);
    if (it == fields.end()) {
        return std::nullopt;
    }
    return static_cast<size32>(std::distance(fields.begin(), it));
}

// true if expression, or an expression nested in it, has a FieldToken with id
bool usesField(const FormulaExpression& expression, const Id& id) {
    return std::ranges::any_of(expression.tokens(), [&id](const FormulaToken& token) {
        if (const auto* field = std::get_if<FieldToken>(&token)) {
            return field->id() == id;
        }
        if (const auto* nested = std::get_if<FormulaExpression>(&token)) {
            return usesField(*nested, id);
        }
        return false;
    });
}

// field name for a position in spec, or "?" if out of bounds
std::string fieldName(const DataFrameSpec& spec, size32 pos) {
    return pos < spec.size() ? spec.getField(pos)->name() : std::string("?");
}

// tokens separated by spaces, nested expressions in brackets, fields by name if found in input
void printExpression(std::ostream& out, const FormulaExpression& expression, const DataFrameSpec& input) {
    out << "(";
    bool first = true;
    for (const FormulaToken& token : expression.tokens()) {
        if (!first) {
            out << " ";
        }
        first = false;
        if (const auto* number = std::get_if<NumberToken>(&token)) {
            out << number->value();
        } else if (const auto* field = std::get_if<FieldToken>(&token)) {
            const std::optional<size32> pos = findPosition(input, field->id());
            out << "[" << (pos ? fieldName(input, *pos) : "?" + field->id()) << "]";
        } else if (const auto* op = std::get_if<OperatorToken>(&token)) {
            out << operatorSymbol(op->op());
        } else if (const auto* nested = std::get_if<FormulaExpression>(&token)) {
            printExpression(out, *nested, input);
        }
    }
    out << ")";
}

void printFields(std::ostream& out, const char* title, const DataFrameSpec& spec) {
    out << "  " << title << " '" << spec.name() << "' (" << spec.size() << " fields)\n";
    for (size32 i = 0; i < spec.size(); ++i) {
        const FieldSpecPtr& field = spec.getField(i);
        out << "    " << i << ": " << field->name() << " [" << columnTypeToString(field->type()) << "] id=" << field->id() << "\n";
    }
}

}  // namespace

void MapStep::debugPrint() const {
    std::ostream& out = std::cout;
    out << "MapStep '" << name() << "' id=" << id() << "\n";
    printFields(out, "input", _input);
    printFields(out, "output", _output);

    out << "  single mappings (" << _mapping.size() << ")\n";
    for (const SingleTransform& tf : _mapping) {
        out << "    " << tf.inputPos << " " << fieldName(_input, tf.inputPos) << " -> " << tf.outputPos << " "
            << fieldName(_output, tf.outputPos) << (tf.function ? " [function]" : "") << "\n";
    }

    out << "  concats (" << _concats.size() << ")\n";
    for (const ConcatTransform& ct : _concats) {
        out << "    {";
        for (size_t i = 0; i < ct.inputPos.size(); ++i) {
            out << (i > 0 ? ", " : "") << ct.inputPos[i] << " " << fieldName(_input, ct.inputPos[i]);
        }
        out << "} sep='" << ct.separator << "' -> " << ct.outputPos << " " << fieldName(_output, ct.outputPos) << "\n";
    }

    out << "  formulas (" << _formulas.size() << ")\n";
    for (const FormulaTransform& ft : _formulas) {
        out << "    ";
        printExpression(out, ft.expression, _input);
        out << " -> " << ft.outputPos << " " << fieldName(_output, ft.outputPos) << "\n";
    }
    out.flush();
}

MapStep::MapStep(const std::string& name, PipelinePtr pipeline, const DataFrameSpec& input, const DataFrameSpec& output) : InOutStep(name, std::move(pipeline), input, output) {
}

void MapStep::removeMapping(size32 input, size32 output) {
    std::erase_if(_mapping, [input, output](const SingleTransform& tf) { return tf.inputPos == input && tf.outputPos == output; });
}

bool MapStep::isOutputMapped(size32 output) const {
    return !canMapOutput(output);
}

void MapStep::removeOutputMappings(size32 output) {
    std::erase_if(_mapping, [output](const SingleTransform& tf) { return tf.outputPos == output; });
    std::erase_if(_concats, [output](const ConcatTransform& ct) { return ct.outputPos == output; });
    std::erase_if(_formulas, [output](const FormulaTransform& ft) { return ft.outputPos == output; });
}

/**
 *
 * @param input id of an input field
 * @param output id of an output field, mapped from at most one input
 */
bool MapStep::map(const Id& input, const Id& output) {
    // throws std::out_of_range for unknown fields
    return map(_input.getPosition(input), _output.getPosition(output));
}

void MapStep::clear() {
    _mapping.clear();
    _concats.clear();
    _formulas.clear();
}

/**
 *
 * @param src position of an input field
 * @param dest position of an output field, mapped from at most one input
 */
bool MapStep::map(size32 src, size32 dest) {
    if (!canMap(src, dest)) {
        return false;
    }
    _mapping.push_back({.inputPos = src, .outputPos = dest, .function = std::nullopt });
    return true;
}

/**
 * no-op if dest is already mapped; the existing mapping and its function are kept
 *
 * @return false if dest is already mapped (from src or another input)
 *
 * @param src position of an input field
 * @param func applied to the input value before it is written to dest
 * @param dest position of an output field, mapped from at most one input
 */
bool MapStep::mapTransform(size32 src, CellFunction func, size32 dest, std::string functionName, FunctionArgs args) {
    if (!canMap(src, dest)) {
        return false;
    }
    _mapping.push_back({.inputPos = src, .outputPos = dest, .function = std::move(func), .functionName = std::move(functionName),
                        .functionArgs = std::move(args)});
    return true;
}

/**
 * no-op if dest is already mapped
 * throws std::invalid_argument for out of bounds positions
 *
 * @return false if src is empty or dest is already mapped (by a single mapping or another concat)
 *
 * @param src positions of input fields, joined in this order. An input can appear more than once.
 * @param dest position of an output field
 * @param separator put between each 2 input values, not before the first or after the last
 */
bool MapStep::mapConcat(std::vector<size32> src, size32 dest, std::string separator) {
    if (src.empty()) {
        return false;
    }
    // check every input, so an out of bounds position throws even if dest is already mapped
    bool canMapAll = true;
    for (const size32 pos : src) {
        canMapAll = canMap(pos, dest) && canMapAll;
    }
    if (!canMapAll) {
        return false;
    }
    _concats.push_back({.inputPos = std::move(src), .outputPos = dest, .separator = std::move(separator)});
    return true;
}

const std::vector<ConcatTransform>& MapStep::concatMapping() const {
    return _concats;
}

/**
 * throws std::invalid_argument for out of bounds positions
 *
 * @return false if dest is already mapped (from src or another input)
 */
bool MapStep::canMap(size32 src, size32 dest) const {
    if (src >= _input.size()) {
        throw std::invalid_argument("Input index " + std::to_string(src) + " is out of bounds");
    }

    return canMapOutput(dest);
}

bool MapStep::canMapOutput(size32 dest) const {
    if (dest >= _output.size()) {
        throw std::invalid_argument("Output index " + std::to_string(dest) + " is out of bounds");
    }

    return std::ranges::find(_mapping, dest, &SingleTransform::outputPos) == _mapping.end() &&
           std::ranges::find(_concats, dest, &ConcatTransform::outputPos) == _concats.end() &&
           std::ranges::find(_formulas, dest, &FormulaTransform::outputPos) == _formulas.end();
}

bool MapStep::mapFormula(FormulaExpression expression, size32 dest) {
    if (expression.tokens().empty() || !canMapOutput(dest)) {
        return false;
    }
    _formulas.push_back({.expression = std::move(expression), .outputPos = dest});
    return true;
}

const std::vector<FormulaTransform>& MapStep::formulaMapping() const {
    return _formulas;
}

/**
 * a concat that uses the field is removed completely. Later input positions shift down by one
 */
void MapStep::removeInputField(const Id& id) {
    const std::optional<size32> position = findPosition(_input, id);
    InOutStep::removeInputField(id);
    if (!position) {
        return;
    }
    std::erase_if(_mapping, [&position](const SingleTransform& tf) { return tf.inputPos == *position; });
    for (SingleTransform& tf : _mapping) {
        if (tf.inputPos > *position) {
            tf.inputPos--;
        }
    }
    std::erase_if(_concats, [&position](const ConcatTransform& ct) { return std::ranges::find(ct.inputPos, *position) != ct.inputPos.end(); });
    // formulas hold input field Ids, not positions, so only the formulas using the field change
    std::erase_if(_formulas, [&id](const FormulaTransform& ft) { return usesField(ft.expression, id); });
    for (ConcatTransform& ct : _concats) {
        for (size32& pos : ct.inputPos) {
            if (pos > *position) {
                pos--;
            }
        }
    }
}

/**
 * later output positions shift down by one
 */
void MapStep::removeOutputField(const Id& id) {
    const std::optional<size32> position = findPosition(_output, id);
    InOutStep::removeOutputField(id);
    if (!position) {
        return;
    }
    std::erase_if(_mapping, [&position](const SingleTransform& tf) { return tf.outputPos == *position; });
    for (SingleTransform& tf : _mapping) {
        if (tf.outputPos > *position) {
            tf.outputPos--;
        }
    }
    std::erase_if(_concats, [&position](const ConcatTransform& ct) { return ct.outputPos == *position; });
    for (ConcatTransform& ct : _concats) {
        if (ct.outputPos > *position) {
            ct.outputPos--;
        }
    }
    std::erase_if(_formulas, [&position](const FormulaTransform& ft) { return ft.outputPos == *position; });
    for (FormulaTransform& ft : _formulas) {
        if (ft.outputPos > *position) {
            ft.outputPos--;
        }
    }
}

void MapStep::clearInputFields() {
    InOutStep::clearInputFields();
    clear();
}

void MapStep::clearOutputFields() {
    InOutStep::clearOutputFields();
    clear();
}

const std::vector<SingleTransform>& MapStep::mapping() const {
    return _mapping;
}

std::vector<size32> MapStep::mappingsFor(size32 input) const {
    std::vector<size32> outputs;
    for (const SingleTransform& tf : _mapping) {
        if (tf.inputPos == input) {
            outputs.push_back(tf.outputPos);
        }
    }
    return outputs;
}
/**
 * copies each mapped input value to its output position, applying the mapping's function if it has one.
 * Each concat joins its input values, with its separator between each 2 values, into its output position.
 * Each formula reads its input fields as real numbers (toReal) and writes its result as text (toString),
 * or leaves its output empty if an input field is empty or "NA". See FormulaExpression::evaluate.
 * Unmapped outputs are empty.
 * fails if a mapped input position is beyond the end of inputRow, if a function throws, or if a formula
 * input is not a number or the formula is malformed
 *
 * @param inputRow values in input field order
 * @param outputRow resized to the output field count; strings are reused to keep their capacity
 */
TransformResultPtr MapStep::execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) {
    outputRow.resize(_output.size());
    for (std::string& value : outputRow) {
        value.clear();
    }

    for (const SingleTransform& tf : _mapping) {
        if (tf.inputPos >= inputRow.size()) {
            return failure("Input index " + std::to_string(tf.inputPos) + " is beyond row size " + std::to_string(inputRow.size()));
        }
        if (!tf.function) {
            outputRow[tf.outputPos].assign(inputRow[tf.inputPos]);
            continue;
        }
        try {
            outputRow[tf.outputPos] = (*tf.function)(inputRow[tf.inputPos]);
        } catch (const std::exception& e) {
            return failure("Input index " + std::to_string(tf.inputPos) + " to output " + std::to_string(tf.outputPos) + ": " + e.what());
        }
    }

    for (const ConcatTransform& ct : _concats) {
        std::string& value = outputRow[ct.outputPos];
        for (size_t i = 0; i < ct.inputPos.size(); ++i) {
            const size32 pos = ct.inputPos[i];
            if (pos >= inputRow.size()) {
                return failure("Input index " + std::to_string(pos) + " is beyond row size " + std::to_string(inputRow.size()));
            }
            if (i > 0) {
                value.append(ct.separator);
            }
            value.append(inputRow[pos]);
        }
    }

    // formulas name input fields by Id: read the field's value in inputRow as a real number.
    // an empty or "NA" cell is a missing value (as determineColumnType in Column.cpp): no value
    // cost: findPosition is a linear search of the input fields, once per field token per row. Kept simple on purpose;
    // if profiling shows a cost, store each formula's field positions and update them when input fields change
    const auto fieldValue = [this, &inputRow](const Id& id) -> std::optional<double> {
        const std::optional<size32> pos = findPosition(_input, id);
        if (!pos) {
            throw std::invalid_argument("unknown input field id " + id);
        }
        if (*pos >= inputRow.size()) {
            throw std::out_of_range("Input index " + std::to_string(*pos) + " is beyond row size " + std::to_string(inputRow.size()));
        }
        const std::string_view cell = inputRow[*pos];
        if (cell.empty() || strutil::equalsIgnoreCase(cell, "NA")) {
            return std::nullopt;
        }
        try {
            return toReal(cell);
        } catch (const std::exception& e) {
            throw std::invalid_argument("field " + _input.getField(*pos)->name() + ": " + e.what());
        }
    };
    for (const FormulaTransform& ft : _formulas) {
        try {
            // a missing value leaves the output empty, as it was cleared above
            if (const std::optional<double> value = ft.expression.evaluate(fieldValue)) {
                outputRow[ft.outputPos] = toString(*value);
            }
        } catch (const std::exception& e) {
            return failure("Formula to output " + std::to_string(ft.outputPos) + ": " + e.what());
        }
    }

    return nullptr;
}

}  // namespace dtp
