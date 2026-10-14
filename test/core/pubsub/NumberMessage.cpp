#include "NumberMessage.h"

namespace dtp {

NumberMessage::NumberMessage(int n) : Message(NUMBER_ID), _data(n) {
}

}  // namespace dtp
