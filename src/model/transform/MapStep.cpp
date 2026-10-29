#include "MapStep.h"

#include <algorithm>
#include <stdexcept>

namespace dtp {

MapStep::MapStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output) : InOutStep(name, input, output) {
}

/**
 * also drops the input if it is left with no outputs
 */
void MapStep::removeMapping(const Id& input, const Id& output) {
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
    _input.getPosition(input);
    _output.getPosition(output);

    for (const auto& [mappedInput, outputs] : _mapping) {
        if (std::ranges::find(outputs, output) == outputs.end()) {
            continue;
        }
        if (mappedInput == input) {
            return;
        }
        throw std::invalid_argument("Output " + output + " already mapped from " + mappedInput);
    }
    _mapping[input].push_back(output);
}

void MapStep::removeInputField(const Id& id) {
    InOutStep::removeInputField(id);
    _mapping.erase(id);
}

/**
 * also drops any input left with no outputs
 */
void MapStep::removeOutputField(const Id& id) {
    InOutStep::removeOutputField(id);
    std::erase_if(_mapping, [&id](auto& entry) {
        std::erase(entry.second, id);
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

const std::unordered_map<Id, std::vector<Id>>& MapStep::mapping() const {
    return _mapping;
}

std::vector<Id> MapStep::mappingsFor(const Id& input) const {
    const auto it = _mapping.find(input);
    if (it == _mapping.end()) {
        return {};
    }
    return it->second;
}
// not yet implemented - reports success so a Transform can run
TransformResult MapStep::execute(std::vector<std::string_view>& inputRow) {
    TransformResult result;



    result.success = true;
    result.stepId = id();
    result.stepName = name();
    return result;
}

}  // namespace dtp
