#include "TransformStep.h"

#include <stdexcept>
#include <utility>

namespace dtp {

TransformStep::TransformStep(const std::string& name, PipelinePtr pipeline) : _id(generateId("st")), _name(name), _pipeline(std::move(pipeline)) {
    if (!_pipeline) {
        throw std::invalid_argument("pipeline cannot be null");
    }
}

const Id& TransformStep::id() const {
    return _id;
}

const std::string& TransformStep::name() const {
    return _name;
}

TransformResultPtr TransformStep::failure(std::string message) const {
    TransformResultPtr result = std::make_shared<TransformResult>();
    result->stepId = _id;
    result->stepName = _name;
    result->message = std::move(message);
    return result;
}

}  // namespace dtp
