#ifndef DTP_FUNCTIONSTEP_H
#define DTP_FUNCTIONSTEP_H
#include "CellFunction.h"
#include "DataFrameSpec.h"
#include "TransformResult.h"
#include "TransformStep.h"

#include <string>
#include <utility>

namespace dtp {


struct FunctionItem {
    std::pair<size32,size32> fields;  // input position -> output position
    std::string name;                 // function name, eg. "trim", "add"
    CellFunction function;            // any function in NumericFunction.h, StringFunction.h (see CellFunction.h)
};
/**
 * apply a transform function between input field and output field
 */
class FunctionStep : public TransformStep {
    std::vector<FunctionItem> _functions;

   protected:
    // only a concrete step can construct a FunctionStep
    FunctionStep(const std::string& name, PipelinePtr pipeline);

   public:
    ~FunctionStep() override = default;

    FunctionStep(const FunctionStep&) = delete;

    FunctionStep(FunctionStep&&) = delete;

    FunctionStep& operator=(const FunctionStep&) = delete;

    FunctionStep& operator=(FunctionStep&&) = delete;
};

using FunctionStepPtr = std::shared_ptr<FunctionStep>;
}  // namespace dtp

#endif
