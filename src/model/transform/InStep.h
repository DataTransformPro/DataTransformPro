#ifndef DTP_INSTEP_H
#define DTP_INSTEP_H
#include "DataFrameSpec.h"

namespace dtp {

/**
 * Create a spec
 */
class InStep {
protected:
    DataFrameSpec _input;

   public:
    InStep(const Id& inputId, const std::string& inputName);

    ~InStep() = default;

    InStep(const InStep&) = delete;

    InStep(InStep&&) = delete;

    InStep& operator=(const InStep&) = delete;

    InStep& operator=(InStep&&) = delete;
};

}  // namespace dtp

#endif
