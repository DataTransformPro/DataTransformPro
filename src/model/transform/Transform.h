#ifndef DTP_TRANSFORM_H
#define DTP_TRANSFORM_H

#include "ExecutionState.h"
#include "Pipeline.h"
#include "StartStep.h"
#include "TransformResult.h"
#include "TransformStep.h"
#include "model/dataframe/DataFrame.h"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace dtp {

/**
 * Collection of steps to transform a single data frame into a new dataframe
 */
class Transform {
    Id _id;
    std::string _name;
    std::string _description;
    StartStep _start;
    std::vector<TransformStepPtr> _steps;
    PipelinePtr _pipeline;  // variables and dataframes shared by all steps. Never null
    //std::filesystem::path _outputFrame;  // batch write to this
    ExecutionStatePtr _config;

   public:
    Transform(const std::string& name, const UserPreferenceListPtr& userPreferenceList);
    ~Transform() = default;

    const Id& id() const;

    const std::string& name() const;

    const StartStep& start() const;

    // pass this to the constructor of each step added to this transform
    const PipelinePtr& pipeline() const;

    void setName(const std::string& name);

    const std::string& description() const;

    void setDescription(const std::string& description);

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
