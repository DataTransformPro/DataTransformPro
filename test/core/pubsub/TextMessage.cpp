#include "TextMessage.h"

#include "core/PubSub.h"

namespace dtp {

TextMessage::TextMessage(const std::string& msg) : Message(TEXT_ID), _data(msg) {
}

}  // namespace dtp
