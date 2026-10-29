#ifndef DTP_TRANSFORMSTEP_H
#define DTP_TRANSFORMSTEP_H
#include "DataFrameSpec.h"
#include "TransformResult.h"

namespace dtp {

/**
 * interface for all steps act on one or more dataframe specs
 */
class TransformStep {
    Id _id;
    std::string _name;

   public:
    TransformStep(const std::string& name);

    virtual ~TransformStep() = default;

    const Id& id() const;

    const std::string& name() const;

    virtual TransformResult execute(std::vector<std::string_view>& inputRow) = 0;

    TransformStep(const TransformStep&) = delete;

    TransformStep(TransformStep&&) = delete;

    TransformStep& operator=(const TransformStep&) = delete;

    TransformStep& operator=(TransformStep&&) = delete;
};

using TransformStepPtr = std::unique_ptr<TransformStep>;
}  // namespace dtp

#endif
