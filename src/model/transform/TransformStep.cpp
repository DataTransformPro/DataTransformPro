#include "TransformStep.h"

namespace dtp {

TransformStep::TransformStep(const std::string& name) : _id(generateId("st")), _name(name)  {
}

const Id& TransformStep::id() const {
    return _id;
}

const std::string& TransformStep::name() const {
    return _name;
}
}  // namespace dtp
