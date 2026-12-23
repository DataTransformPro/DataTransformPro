#include "StartStep.h"

#include "StringFunction.h"

#include <ranges>

namespace dtp {

StartStep::StartStep() : _name("Specify data frames") {
}

StartStep::StartStep(const std::string& name) : _name(name) {
}

/**
 * adding the same dataframe again replaces its spec
 *
 * @param dataframe its name must be unique among the inputs
 * @return false if dataframe is null, or a different dataframe with that name exists
 * @throws std::invalid_argument if dataframe has no metadata or is not loaded
 */
bool StartStep::addInput(const DataFramePtr& dataframe) {
    if (!dataframe) return false;
    for (const auto& [id, spec] : _input) {
        if (id != dataframe->id() && spec->name() == dataframe->name()) return false;
    }
    _input.insert_or_assign(dataframe->id(), std::make_shared<DataFrameSpec>(makeDataFrameSpec(dataframe)));
    return true;
}

void StartStep::removeInput(const Id& dataframeId) {
    if (dataframeId.empty()) return;
    _input.erase(dataframeId);
}

void StartStep::clearInputs() {
    _input.clear();
}

StepType StartStep::type() {
    return StepType::START;
}

DataFrameSpecPtr StartStep::inputById(const Id& dataframeId) {
    if (dataframeId.empty() || dataframeId == NO_ID) return nullptr;
    const auto it = _input.find(dataframeId);
    return it == _input.end() ? nullptr : it->second;
}

/**
 * duplicate names not an issue, as UI takes care of this issue when loading files
 * @param dataframe
 * @return
 */
DataFrameSpecPtr StartStep::inputByName(const std::string& dataframe) {
    if (dataframe.empty()) return nullptr;
    for (const auto& spec : _input | std::views::values) {
        if (spec->name() == dataframe) return spec;
    }
    return nullptr;
}

void StartStep::setName(const std::string& name) {
    if (trim(name).empty()) return;
    _name = name;
}

const std::string& StartStep::name() const {
    return _name;
}

const std::unordered_map<Id, DataFrameSpecPtr>& StartStep::inputs() const {
    return _input;
}
}  // namespace dtp
