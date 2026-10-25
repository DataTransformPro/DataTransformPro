#ifndef DTP_INOUTSTEP_H
#define DTP_INOUTSTEP_H
#include "DataFrameSpec.h"
#include "TransformStep.h"

namespace dtp {

/**
 * interface for all steps which convert an input dataframe to an output dataframe
 */
class InOutStep : public TransformStep {
protected:
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    InOutStep(const std::string& name);

    ~InOutStep() override = default;

    InOutStep(const InOutStep&) = delete;

    InOutStep(InOutStep&&) = delete;

    InOutStep& operator=(const InOutStep&) = delete;

    InOutStep& operator=(InOutStep&&) = delete;
};

}  // namespace dtp

#endif
