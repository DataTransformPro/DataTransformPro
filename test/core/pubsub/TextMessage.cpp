#include "TextMessage.h"

#include "core/PubSub.h"

namespace dtp {

TextMessage::TextMessage(const std::string& msg) : Message(TEXT_ID), _data(msg) {
}

TextMessage::~TextMessage() {
}

}  // namespace dtp
