#ifndef DTP_REORDERSTEP_H
#define DTP_REORDERSTEP_H
#include "InOutStep.h"
#include "TransformStep.h"

namespace dtp {

class ReorderStep : public InOutStep {
   public:
    ReorderStep(const std::string& name, const DataFramePtr& input, const DataFramePtr& output);

    ~ReorderStep() override = default;

    void moveField(const Id& id, size32 newPosition);

    TransformResult execute(std::vector<std::string_view>& inputRow) override;

    ReorderStep(const ReorderStep&) = delete;

    ReorderStep(ReorderStep&&) = delete;

    ReorderStep& operator=(const ReorderStep&) = delete;

    ReorderStep& operator=(ReorderStep&&) = delete;
};

}  // namespace dtp

#endif
