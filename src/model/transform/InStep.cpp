#include "InStep.h"

#include <memory>

namespace dtp {

InStep::InStep(const std::string& name) : TransformStep(name) {
}

void InStep::addInput(const DataFramePtr& input) {
    if (input) {
        _input.emplace(input->id(), std::make_shared<DataFrameSpec>(makeDataFrameSpec(input)));
    }
}

void InStep::removeInput(const Id& dataframeId) {
    if (dataframeId.empty())
        return;
    _input.erase(dataframeId);
}

void InStep::clearInputs() {
    _input.clear();
}

}  // namespace dtp
