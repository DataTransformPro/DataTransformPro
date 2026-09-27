#ifndef DTP_MESSAGE_H
#define DTP_MESSAGE_H
#include "Global.h"

namespace dtp {

using MessageId = size32;

class Message {
    MessageId _id;

   public:
    explicit Message(MessageId id);

    Message();

    virtual ~Message() = default;

    MessageId id() const;

   protected:
    void setId(MessageId id);

   public:
    Message(const Message&) = delete;

    Message(Message&&) = delete;

    Message& operator=(const Message&) = delete;

    Message& operator=(Message&&) = delete;
};

}  // namespace dtp

#endif
