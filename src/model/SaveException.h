#ifndef DTP_SAVEEXCEPTION_H
#define DTP_SAVEEXCEPTION_H
#include "core/AppException.h"

namespace dtp {

class SaveException : public AppException {
   public:
    using AppException::AppException;
};

}  // namespace dtp

#endif
