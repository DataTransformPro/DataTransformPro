#ifndef DTP_FUNCTIONSTEP_H
#define DTP_FUNCTIONSTEP_H
#include "CellFunction.h"
#include "DataFrameSpec.h"
#include "TransformResult.h"

#include <string>
#include <utility>

namespace dtp {


// the kind of a concrete step. A view uses it to choose the dialog that edits the step
enum class StepType { MAP, REORDER };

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

    virtual StepType type() const = 0;

    // returns nullptr on success; a failure result names the step and its error message
    virtual TransformResultPtr execute(std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) = 0;

    FunctionStep(const FunctionStep&) = delete;

    FunctionStep(FunctionStep&&) = delete;

   protected:
    // a failure result for execute(), naming this step. allocate only on failure, so a successful row costs no allocation
    TransformResultPtr failure(std::string message) const;

   public:

    FunctionStep& operator=(const FunctionStep&) = delete;

    FunctionStep& operator=(FunctionStep&&) = delete;
};

using FunctionStepPtr = std::shared_ptr<FunctionStep>;
}  // namespace dtp

#endif
