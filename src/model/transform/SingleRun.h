#ifndef DTP_SINGLERUN_H
#define DTP_SINGLERUN_H
#include "Transform.h"

#include <memory>

namespace dtp {

/**
 * A single execution of a transform
 */
class SingleRun {
    std::string _id;
    TransformPtr _transform;
    TransformResultPtr _result;

   public:
    SingleRun(TransformPtr transform);
    ~SingleRun() = default;

    TransformResultPtr execute();

    const std::string& id() const;

    TransformResultPtr result() const;

    SingleRun(const SingleRun&) = delete;

    SingleRun(SingleRun&&) = delete;

    SingleRun& operator=(const SingleRun&) = delete;

    SingleRun& operator=(SingleRun&&) = delete;
};

using SingleRunPtr = std::shared_ptr<SingleRun>;

}  // namespace dtp

#endif
