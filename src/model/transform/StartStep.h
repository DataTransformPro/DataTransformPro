#ifndef DTP_STARTSTEP_H
#define DTP_STARTSTEP_H

#include "DataFrameSpec.h"
#include "TransformStep.h"
#include "model/dataframe/DataFrame.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dtp {

/**
 * All transforms include this as the first step, when input data frames are defined
 *
 */
class StartStep {
    std::string _name;
    std::unordered_map<Id, DataFrameSpecPtr> _input;

   public:
    StartStep();

    explicit StartStep(const std::string& name);

    ~StartStep() = default;

    static StepType type();

    // ignores a blank name
    void setName(const std::string& name);

    const std::string& name() const;

    // keyed by dataframe id
    const std::unordered_map<Id, DataFrameSpecPtr>& inputs() const;

    bool addInput(const DataFramePtr& dataframe);

    void removeInput(const Id& dataframeId);

    DataFrameSpecPtr inputById(const Id& dataframeId);

    DataFrameSpecPtr inputByName(const std::string& dataframe);

    void clearInputs();

    StartStep(const StartStep&) = delete;

    StartStep(StartStep&&) = delete;

    StartStep& operator=(const StartStep&) = delete;

    StartStep& operator=(StartStep&&) = delete;
};

using StartStepPtr = std::shared_ptr<StartStep>;

}  // namespace dtp

#endif
