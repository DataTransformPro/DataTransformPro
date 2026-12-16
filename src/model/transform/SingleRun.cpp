#include "SingleRun.h"

#include <stdexcept>
#include <utility>

namespace dtp {

SingleRun::SingleRun(TransformPtr transform) : _id(generateUuid()), _transform(std::move(transform)) {
    if (_transform == nullptr) {
        throw std::runtime_error("SingleRun requires a valid Transform");
    }
}

TransformResultPtr SingleRun::execute() {
    _result = _transform->execute();
    return _result;
}

const std::string& SingleRun::id() const {
    return _id;
}

TransformResultPtr SingleRun::result() const {
    return _result;
}

}  // namespace dtp
