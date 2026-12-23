#ifndef DTP_VARIABLESTEP_H
#define DTP_VARIABLESTEP_H
#include "TransformStep.h"

namespace dtp {

/**
 * create or define variables
 * one of these must be the first step in a transform
 */
class VariableStep : public TransformStep {


   public:
    VariableStep(const VariableStep&) = delete;

    VariableStep(VariableStep&&) = delete;

    VariableStep& operator=(const VariableStep&) = delete;

    VariableStep& operator=(VariableStep&&) = delete;
};

}  // namespace dtp

#endif
