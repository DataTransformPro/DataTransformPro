#include "FunctionStep.h"

namespace dtp {

FunctionStep::FunctionStep(const std::string& name) : _id(generateId("st")), _name(name)  {
}

const Id& FunctionStep::id() const {
    return _id;
}

const std::string& FunctionStep::name() const {
    return _name;
}

TransformResultPtr FunctionStep::failure(std::string message) const {
    TransformResultPtr result = std::make_shared<TransformResult>();
    result->stepId = _id;
    result->stepName = _name;
    result->message = std::move(message);
    return result;
}
}  // namespace dtp
