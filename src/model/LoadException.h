#ifndef DTP_LOADEXCEPTION_H
#define DTP_LOADEXCEPTION_H
#include "core/AppException.h"

class LoadException : public AppException {
   public:
    using AppException::AppException;
};

#endif
