#ifndef DTP_OUTSTEP_H
#define DTP_OUTSTEP_H
#include "DataFrameSpec.h"

namespace dtp {

/**
 * Create an output spec
 */

class OutStep {

protected:
    DataFrameSpec _output;

   public:
    OutStep(const Id& outputId, const std::string& outputName);

    ~OutStep() = default;

    OutStep(const OutStep&) = delete;

    OutStep(OutStep&&) = delete;

    OutStep& operator=(const OutStep&) = delete;

    OutStep& operator=(OutStep&&) = delete;
};

}  // namespace dtp

#endif
