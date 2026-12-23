#include "FunctionStep.h"

#include <utility>

namespace dtp {

FunctionStep::FunctionStep(const std::string& name, PipelinePtr pipeline) : TransformStep(name, std::move(pipeline)) {
}

}  // namespace dtp
