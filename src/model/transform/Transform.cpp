#include "Transform.h"

#include "TransformException.h"

#include <array>

namespace dtp {

Transform::Transform(const DataFramePtr& input, const std::filesystem::path& output) : _id(generateId("tr")), _inputFrame(input), _outputFrame(output) {
    if (_inputFrame == nullptr) {
        throw std::runtime_error("Transform requires a valid input Dataframe");
    }
}

const Id& Transform::id() const {
    return _id;
}

const std::string& Transform::name() const {
    return _name;
}

void Transform::setName(const std::string& name) {
    _name = name;
}

const std::string& Transform::description() const {
    return _description;
}

void Transform::setDescription(const std::string& description) {
    _description = description;
}

const DataFramePtr& Transform::inputFrame() const {
    return _inputFrame;
}

const std::filesystem::path& Transform::outputFrame() const {
    return _outputFrame;
}

void Transform::addStep(FunctionStepPtr step) {
    if (!step) {
        return;
    }
    _steps.push_back(std::move(step));
}

void Transform::removeStep(const Id& step) {
    std::erase_if(_steps, [&step](const FunctionStepPtr& s) { return s->id() == step; });
}

size32 Transform::size() const {
    return _steps.size();
}

TransformResult Transform::execute() {
    TransformResult result;
    try {
        const size64 rows = _inputFrame->rowCount();

        std::vector<std::string_view> row;
        // a step reads views into one buffer while writing the other, so it never overwrites its own input
        std::array<std::vector<std::string>, 2> outputRows;

        // process 1 row at a time through the steps, stopping at the first failed step.
        // each step's output is the next step's input
        for (size64 i = 0; i < rows; i++) {
            _inputFrame->row(i, row);
            for (size_t s = 0; s < _steps.size(); s++) {
                std::vector<std::string>& outputRow = outputRows[s % 2];
                TransformResult stepResult = _steps[s]->execute(row, outputRow);
                if (!stepResult.success) {
                    stepResult.transformId = _id;
                    stepResult.transformName = _name;
                    stepResult.row = i + 1;
                    return stepResult;
                }
                // safe to overwrite: the step has finished reading row
                row.assign(outputRow.begin(), outputRow.end());
            }
            row.clear();
        }
        result.success = true;
    } catch (TransformException& e) {
        result.success = false;
        result.message = e.error();
    } catch (std::exception& e) {
        result.success = false;
        result.message = e.what();

    } catch (...) {
        result.success = false;
    }
    return result;
}
}  // namespace dtp
