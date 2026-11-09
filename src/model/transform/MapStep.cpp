#include "MapStep.h"

#include <algorithm>
#include <optional>
#include <stdexcept>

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

}  // namespace

MapStep::MapStep(const std::string& name, const DataFrameSpec& input, const DataFrameSpec& output) : InOutStep(name, input, output) {
}



/**
 * also drops the input if it is left with no outputs
 */
void MapStep::removeMapping(size32 input, size32 output) {
    const auto it = _mapping.find(input);
    if (it == _mapping.end()) {
        return;
    }
    std::erase(it->second, output);
    if (it->second.empty()) {
        _mapping.erase(it);
    }
}

/**
 *
 * @param input id of an input field
 * @param output id of an output field, mapped from at most one input
 */
void MapStep::map(const Id& input, const Id& output) {
    // throws std::out_of_range for unknown fields
    map(_input.getPosition(input), _output.getPosition(output));
}

/**
 *
 * @param src position of an input field
 * @param dest position of an output field, mapped from at most one input
 */
void MapStep::map(size32 src, size32 dest) {
    if (src >= _input.size()) {
        throw std::invalid_argument("Input index " + std::to_string(src) + " is out of bounds");
    }

    if (dest >= _output.size()) {
        throw std::invalid_argument("Output index " + std::to_string(dest) + " is out of bounds");
    }

    for (const auto& [mappedInput, outputs] : _mapping) {
        if (std::ranges::find(outputs, dest) == outputs.end()) {
            continue;
        }
        if (mappedInput == src) {
            return;
        }
        throw std::invalid_argument("Output " + std::to_string(dest) + " already mapped from " + std::to_string(mappedInput));
    }
    _mapping[src].push_back(dest);
}

/**
 * later input positions shift down by one
 */
void MapStep::removeInputField(const Id& id) {
    const std::optional<size32> position = findPosition(_input, id);
    InOutStep::removeInputField(id);
    if (!position) {
        return;
    }
    _mapping.erase(*position);

    std::unordered_map<size32, std::vector<size32>> shifted;
    for (auto& [input, outputs] : _mapping) {
        shifted[input > *position ? input - 1 : input] = std::move(outputs);
    }
    _mapping = std::move(shifted);
}

/**
 * also drops any input left with no outputs; later output positions shift down by one
 */
void MapStep::removeOutputField(const Id& id) {
    const std::optional<size32> position = findPosition(_output, id);
    InOutStep::removeOutputField(id);
    if (!position) {
        return;
    }
    std::erase_if(_mapping, [&position](auto& entry) {
        std::erase(entry.second, *position);
        for (size32& output : entry.second) {
            if (output > *position) {
                output--;
            }
        }
        return entry.second.empty();
    });
}

void MapStep::clearInputFields() {
    InOutStep::clearInputFields();
    _mapping.clear();
}

void MapStep::clearOutputFields() {
    InOutStep::clearOutputFields();
    _mapping.clear();
}

const std::unordered_map<size32, std::vector<size32>>& MapStep::mapping() const {
    return _mapping;
}

std::vector<size32> MapStep::mappingsFor(size32 input) const {
    const auto it = _mapping.find(input);
    if (it == _mapping.end()) {
        return {};
    }
    return it->second;
}
/**
 * copies each mapped input value to its output positions. Unmapped outputs are empty.
 * fails if a mapped input position is beyond the end of inputRow
 *
 * @param inputRow values in input field order
 * @param outputRow resized to the output field count; strings are reused to keep their capacity
 */
TransformResult MapStep::execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) {
    TransformResult result;
    result.stepId = id();
    result.stepName = name();

    outputRow.resize(_output.size());
    for (std::string& value : outputRow) {
        value.clear();
    }

    for (const auto& [input, outputs] : _mapping) {
        if (input >= inputRow.size()) {
            result.message = "Input index " + std::to_string(input) + " is beyond row size " + std::to_string(inputRow.size());
            return result;
        }
        for (const size32 output : outputs) {
            outputRow[output].assign(inputRow[input]);
        }
    }

    result.success = true;
    return result;
}

}  // namespace dtp
