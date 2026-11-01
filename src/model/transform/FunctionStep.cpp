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
}  // namespace dtp
