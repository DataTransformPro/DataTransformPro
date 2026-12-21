#ifndef DTP_STARTSTEP_H
#define DTP_STARTSTEP_H
#include "InStep.h"

namespace dtp {

/**
 * All transforms include this as the first step, when input data frames are defined
 *
 */
class StartStep: public InStep {
   public:
    StartStep(const std::string& name);

    StartStep(const StartStep&) = delete;

    StartStep(StartStep&&) = delete;

    StartStep& operator=(const StartStep&) = delete;

    StartStep& operator=(StartStep&&) = delete;
};

}  // namespace dtp

#endif
