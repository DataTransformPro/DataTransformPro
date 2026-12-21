#ifndef DTP_TRANSFORM_H
#define DTP_TRANSFORM_H
#include "TransformResult.h"
#include "TransformStep.h"
#include "model/dataframe/DataFrame.h"

#include <vector>
#include <memory>

namespace dtp {

/**
 * Collection of steps to transform a single data frame into a new dataframe
 */
class Transform {
    Id _id;
    std::string _name;
    std::string _description;
    std::vector<TransformStepPtr> _steps;
    DataFramePtr _inputFrame;
    std::filesystem::path _outputFrame;  // batch write to this

   public:
    Transform(const DataFramePtr& input, const std::filesystem::path& output);

    ~Transform() = default;

    const Id& id() const;

    const std::string& name() const;

    void setName(const std::string& name);

    const std::string& description() const;

    void setDescription(const std::string& description);

    const DataFramePtr& inputFrame() const;

    const std::filesystem::path& outputFrame() const;

    void addStep(TransformStepPtr step);

    TransformStepPtr step(size32 index);

    void removeStep(const Id& step);

    TransformResultPtr execute() const;

    size32 size() const;

    Transform(const Transform&) = delete;

    Transform(Transform&&) = delete;

    Transform& operator=(const Transform&) = delete;

    Transform& operator=(Transform&&) = delete;
};

using TransformPtr = std::shared_ptr<Transform>;

}  // namespace dtp

#endif
