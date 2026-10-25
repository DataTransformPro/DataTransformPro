#include "TransformStep.h"

namespace dtp {

TransformStep::TransformStep() : _id(generateId("st")) {
}

const Id& TransformStep::id() const {
    return _id;
}
}  // namespace dtp
