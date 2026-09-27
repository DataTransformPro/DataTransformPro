#ifndef DTP_LOADEXCEPTION_H
#define DTP_LOADEXCEPTION_H
#include "core/AppException.h"

namespace dtp {

class LoadException : public AppException {
   public:
    using AppException::AppException;
};

}  // namespace dtp

#endif
