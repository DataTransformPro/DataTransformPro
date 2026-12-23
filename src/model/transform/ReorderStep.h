#ifndef DTP_REORDERSTEP_H
#define DTP_REORDERSTEP_H
#include "InOutStep.h"
#include "FunctionStep.h"

#include <vector>

namespace dtp {

/**
 * Copies input values to the output in a new field order
 */
class ReorderStep : public InOutStep {
    std::vector<size32> _order;  // output position -> input position

   public:
    ReorderStep(const std::string& name, PipelinePtr pipeline, const DataFrameSpec& input, const DataFrameSpec& output);

    ~ReorderStep() override = default;

    // moves the output field and its input position together
    void moveField(const Id& id, size32 newPosition);

    // input position for each output position, in output order
    const std::vector<size32>& inputPositions() const;

    // new output field reads the input at its own position
    void addOutputField(const FieldSpecPtr& field) override;

    // also removes the output fields read from this input
    void removeInputField(const Id& id) override;

    void removeOutputField(const Id& id) override;

    // also clears the output fields, as they have no input left
    void clearInputFields() override;

    void clearOutputFields() override;

    StepType type() const override { return StepType::REORDER; }

    TransformResultPtr execute(const ExecutionStatePtr& config, std::vector<std::string_view>& inputRow, std::vector<std::string>& outputRow) override;

    // prints name, input/output fields and the input position of each output field to std::cout
    void debugPrint() const;

    ReorderStep(const ReorderStep&) = delete;

    ReorderStep(ReorderStep&&) = delete;

    ReorderStep& operator=(const ReorderStep&) = delete;

    ReorderStep& operator=(ReorderStep&&) = delete;
};

using ReorderStepPtr = std::shared_ptr<ReorderStep>;
}  // namespace dtp

#endif
