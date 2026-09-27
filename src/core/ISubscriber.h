#ifndef DTP_ISUBSCRIBER_H
#define DTP_ISUBSCRIBER_H

#include "Message.h"

namespace dtp {

class ISubscriber {
   public:
    virtual ~ISubscriber() = default;
    virtual void handleMessage(Message* msg) = 0;
};

}  // namespace dtp

#endif
