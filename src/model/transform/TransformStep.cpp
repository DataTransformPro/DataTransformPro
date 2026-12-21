#include "TransformStep.h"

namespace dtp {

TransformStep::TransformStep(const std::string& name) : _id(generateId("st")), _name(name) {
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
