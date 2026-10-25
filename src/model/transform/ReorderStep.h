#ifndef DTP_REORDERSTEP_H
#define DTP_REORDERSTEP_H
#include "TransformStep.h"

namespace dtp {

class ReorderStep : public TransformStep {
   public:
    ReorderStep() = default;

    ~ReorderStep() override = default;

    ReorderStep(const ReorderStep&) = delete;

    ReorderStep(ReorderStep&&) = delete;

    ReorderStep& operator=(const ReorderStep&) = delete;

    ReorderStep& operator=(ReorderStep&&) = delete;
};

}  // namespace dtp

#endif
