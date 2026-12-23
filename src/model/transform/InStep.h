#ifndef DTP_INSTEP_H
#define DTP_INSTEP_H
#include "DataFrameSpec.h"
#include "TransformStep.h"
#include "model/dataframe/DataFrame.h"

#include <string>
#include <unordered_map>

namespace dtp {

/**
 * Create a spec
 */
class InStep : public TransformStep {
    std::unordered_map<Id, DataFrameSpecPtr> _input;

protected:
    InStep(const std::string& name, PipelinePtr pipeline);

   public:
    ~InStep() override = default;

    void addInput(const DataFramePtr& input);

    void removeInput(const Id& dataframeId);

    void clearInputs();

    InStep(const InStep&) = delete;

    InStep(InStep&&) = delete;

    InStep& operator=(const InStep&) = delete;

    InStep& operator=(InStep&&) = delete;
};

}  // namespace dtp

#endif
