#include "ReorderStep.h"

namespace dtp {

ReorderStep::ReorderStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output) : InOutStep(name, input, output) {
}

/**
 *
 * @param id reorder output fields
 * @param newPosition
 */
void ReorderStep::moveField(const Id& id, size32 newPosition) {
    if (newPosition >= _output.size()) {
        return;
    }
    const FieldSpecsPtr f = _output.getField(id);
    const size32 oldPos = _output.getPosition(f->id());
    if (oldPos == newPosition) {
        return;
    }
    _output.removeField(oldPos);
    _output.insertField(newPosition, f);
}
// not yet implemented - reports success so a Transform can run
TransformResult ReorderStep::execute(std::vector<std::string_view>& inputRow) {
    TransformResult result;
    result.success = true;
    result.stepId = id();
    result.stepName = name();
    return result;
}
}  // namespace dtp
