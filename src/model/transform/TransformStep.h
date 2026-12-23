#ifndef DTP_TRANSFORMSTEP_H
#define DTP_TRANSFORMSTEP_H
#include "DataFrameSpec.h"
#include "ExecutionState.h"
#include "Pipeline.h"
#include "TransformResult.h"
#include "core/Id.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dtp {

// the kind of a concrete step. A view uses it to choose the dialog that edits the step
enum class StepType { START, VARIABLE, MAP, REORDER };

/**
 * abstract base for every step of a Transform. a step converts one input row to one output row
 */
class TransformStep {
    Id _id;
    std::string _name;

   protected:
    // shared with the Transform and its other steps. Never null
    PipelinePtr _pipeline;

    // only a concrete step can construct a TransformStep
    // throws std::invalid_argument if pipeline is null
    TransformStep(const std::string& name, PipelinePtr pipeline);

    // a failure result for execute(), naming this step. allocate only on failure, so a successful row costs no allocation
    TransformResultPtr failure(std::string message) const;

   public:
    virtual ~TransformStep() = default;

    const Id& id() const;

    const std::string& name() const;

    virtual StepType type() const = 0;

    // returns nullptr on success; a failure result names the step and its error message
    virtual TransformResultPtr execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) = 0;

    TransformStep(const TransformStep&) = delete;

    TransformStep(TransformStep&&) = delete;

    TransformStep& operator=(const TransformStep&) = delete;

    TransformStep& operator=(TransformStep&&) = delete;
};

using TransformStepPtr = std::shared_ptr<TransformStep>;

}  // namespace dtp

#endif
