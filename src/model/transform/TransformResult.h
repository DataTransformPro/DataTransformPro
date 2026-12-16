#ifndef DTP_TRANSFORMRESULT_H
#define DTP_TRANSFORMRESULT_H
#include <memory>
#include <string>

#include "core/Id.h"

namespace dtp {

struct TransformResult {
    bool success = false;
    std::string message;
    Id transformId;
    Id stepId;
    std::string transformName;
    std::string stepName;
    size64 row{};
};

using TransformResultPtr = std::shared_ptr<TransformResult>;

}  // namespace dtp

#endif
