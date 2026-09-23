#ifndef DTP_SAVEEXCEPTION_H
#define DTP_SAVEEXCEPTION_H
#include "core/AppException.h"

class SaveException : public AppException {
   public:
    using AppException::AppException;
};

#endif
