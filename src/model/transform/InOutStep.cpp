#include "InOutStep.h"

namespace dtp {

InOutStep::InOutStep(const Id& inputId, const std::string& inputName, const Id& outputId,
                     const std::string& outputName)
    : _input(inputId, inputName), _output(outputId, outputName) {
}

}  // namespace dtp
