#ifndef DTP_MATHEXCEPTION_H
#define DTP_MATHEXCEPTION_H
#include "core/AppException.h"

namespace dtp {

class MathException : public AppException {
   public:
    using AppException::AppException;
};

}  // namespace dtp

#endif
