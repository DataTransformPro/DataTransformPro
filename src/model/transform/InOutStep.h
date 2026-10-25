#ifndef DTP_INOUTSTEP_H
#define DTP_INOUTSTEP_H
#include "DataFrameSpec.h"

namespace dtp {

/**
 * interface for all steps which convert an input dataframe to an output dataframe
 */
class InOutStep {

protected:
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    InOutStep(const Id& inputId, const std::string& inputName, const Id& outputId,
              const std::string& outputName);

    ~InOutStep() = default;

    InOutStep(const InOutStep&) = delete;

    InOutStep(InOutStep&&) = delete;

    InOutStep& operator=(const InOutStep&) = delete;

    InOutStep& operator=(InOutStep&&) = delete;
};

}  // namespace dtp

#endif
