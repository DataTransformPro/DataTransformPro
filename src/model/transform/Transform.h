#ifndef DTP_TRANSFORM_H
#define DTP_TRANSFORM_H
#include "TransformStep.h"

#include <vector>
#include <memory>

namespace dtp {

/**
 * Collection of steps to transform a single data frame into a new dataframe
 */
class Transform {
    std::vector<std::unique_ptr<TransformStep>> _steps;

   public:
    Transform() = default;

    ~Transform() = default;

    void addStep(std::unique_ptr<TransformStep> step);

    void removeStep(const Id& step);

    size32 size() const;

    Transform(const Transform&) = delete;

    Transform(Transform&&) = delete;

    Transform& operator=(const Transform&) = delete;

    Transform& operator=(Transform&&) = delete;
};

}  // namespace dtp

#endif
