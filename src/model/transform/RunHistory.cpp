#include "RunHistory.h"

#include <stdexcept>

namespace dtp {

RunHistory::RunHistory(const TransformPtr& transform): _transform(transform) {
    if (_transform == nullptr) {
        throw std::runtime_error("RunHistory requires a valid Transform");
    }
}

void RunHistory::addResult(TransformResultPtr result) {
    _results.push_back(result);
}

const std::vector<TransformResultPtr>& RunHistory::results() const {
    return _results;
}

TransformPtr RunHistory::transform() const {
    return _transform;
}

} // dtp