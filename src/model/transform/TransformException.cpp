#include "TransformException.h"

namespace dtp {

TransformException::TransformException(const Id& stepId, const std::string& stepName, const std::string& error)
    : runtime_error(error), _stepId(stepId), _stepName(stepName) {
}

const Id& TransformException::stepId() const {
    return _stepId;
}

const std::string& TransformException::stepName() const {
    return _stepName;
}

const char* TransformException::error() const {
    return what();
}

}  // namespace dtp
