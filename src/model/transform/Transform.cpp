#include "Transform.h"

namespace dtp {

void Transform::addStep(std::unique_ptr<TransformStep> step) {
    if (!step) {
        return;
    }
    _steps.push_back(std::move(step));
}

void Transform::removeStep(const Id& step) {
    std::erase_if(_steps, [&step](const std::unique_ptr<TransformStep>& s) { return s->id() == step; });
}

size32 Transform::size() const {
    return _steps.size();
}

}  // namespace dtp
