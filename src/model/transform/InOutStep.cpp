#include "InOutStep.h"

namespace dtp {

InOutStep::InOutStep(const std::string& name) : TransformStep(name), _input(DataFrameSpec("input")), _output(DataFrameSpec("output")) {
}


}  // namespace dtp
