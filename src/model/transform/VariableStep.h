#ifndef DTP_VARIABLESTEP_H
#define DTP_VARIABLESTEP_H
#include "FieldSpec.h"
#include "TransformStep.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace dtp {

/**
 * create or define variables
 * one of these must be the first step in a transform
 *
 * the variables are stored in the shared pipeline, so all steps of the transform can use them
 */
class VariableStep : public TransformStep {

    bool _allVariablesCreated = false;

   public:
    // throws std::invalid_argument if pipeline is null
    VariableStep(const std::string& name, PipelinePtr pipeline);

    ~VariableStep() override = default;

    // the new variable has no value. Returns false if var is null, or a different variable has the same name
    bool addVariable(FieldSpecPtr var) const;

    StepType type() const override { return StepType::VARIABLE; }

    // unlike other steps, does not process rows: inputRow is not copied, and outputRow is not changed.
    // The first call creates the pipeline's runtime dataframes. Does not change the value of any variable
    TransformResultPtr execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override;

    VariableStep(const VariableStep&) = delete;

    VariableStep(VariableStep&&) = delete;

    VariableStep& operator=(const VariableStep&) = delete;

    VariableStep& operator=(VariableStep&&) = delete;

private:
    void createVariables(const ExecutionStatePtr& config);
};

using VariableStepPtr = std::shared_ptr<VariableStep>;

}  // namespace dtp

#endif
