#ifndef DTP_TRANSFORMEXCEPTION_H
#define DTP_TRANSFORMEXCEPTION_H
#include <stdexcept>
#include <string>

#include "core/Id.h"

namespace dtp {

/**
 * thrown when a transform step fails. Carries the failing step's id and name.
 */
class TransformException : public std::runtime_error {
    Id _stepId;
    std::string _stepName;

   public:
    TransformException(const Id& stepId, const std::string& stepName, const std::string& error);

    const Id& stepId() const;

    const std::string& stepName() const;

    const char* error() const;
};

}  // namespace dtp

#endif
