#ifndef DTP_VARIABLESTEP_H
#define DTP_VARIABLESTEP_H

namespace dtp {

class VariableStep {
   public:
    VariableStep(const VariableStep&) = delete;

    VariableStep(VariableStep&&) = delete;

    VariableStep& operator=(const VariableStep&) = delete;

    VariableStep& operator=(VariableStep&&) = delete;
};

}  // namespace dtp

#endif
