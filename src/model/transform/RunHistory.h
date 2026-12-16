#ifndef DTP_RUNHISTORY_H
#define DTP_RUNHISTORY_H
#include "Transform.h"

namespace dtp {

/**
 * For each transform store a history of debug runs through the transform
 */
class RunHistory {
    TransformPtr _transform;
    std::vector<TransformResultPtr> _results;

   public:
    RunHistory(const TransformPtr& transform);

    void addResult(TransformResultPtr result);

    const std::vector<TransformResultPtr>& results() const;

    TransformPtr transform() const;

    RunHistory(const RunHistory&) = delete;

    RunHistory(RunHistory&&) = delete;

    RunHistory& operator=(const RunHistory&) = delete;

    RunHistory& operator=(RunHistory&&) = delete;
};

}  // namespace dtp

#endif
