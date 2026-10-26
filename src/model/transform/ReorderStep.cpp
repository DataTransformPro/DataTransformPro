#include "ReorderStep.h"

namespace dtp {

ReorderStep::ReorderStep(const std::string& name) :InOutStep(name){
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
    const FieldSpec f = _output.getField(id);
    size32 oldPos = _output.getPosition(f.id());
    if (oldPos == newPosition) {
        return;
    }
    _output.removeField(oldPos);
    _output.insertField(newPosition, f);
}
}  // namespace dtp
