#ifndef DTP_FUNCTIONSTEP_H
#define DTP_FUNCTIONSTEP_H
#include "CellFunction.h"
#include "DataFrameSpec.h"
#include "TransformResult.h"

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
class FunctionStep {
    Id _id;
    std::string _name;
    std::vector<FunctionItem> _functions;
   public:
    FunctionStep(const std::string& name);

    virtual ~FunctionStep() = default;

    const Id& id() const;

    const std::string& name() const;

    virtual TransformResult execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) = 0;

    FunctionStep(const FunctionStep&) = delete;

    FunctionStep(FunctionStep&&) = delete;

    FunctionStep& operator=(const FunctionStep&) = delete;

    FunctionStep& operator=(FunctionStep&&) = delete;
};

using FunctionStepPtr = std::unique_ptr<FunctionStep>;
}  // namespace dtp

#endif
