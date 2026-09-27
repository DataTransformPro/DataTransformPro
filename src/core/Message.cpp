#include "Message.h"

namespace dtp {

Message::Message() : _id(0) {
}

Message::Message(MessageId id) : _id(id) {
}

MessageId Message::id() const {
    return _id;
}

void Message::setId(MessageId id) {
    _id = id;
}

}  // namespace dtp
