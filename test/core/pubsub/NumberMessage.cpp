#include "NumberMessage.h"

NumberMessage::NumberMessage(int n) : Message(NUMBER_ID), _data(n) {
}

NumberMessage::~NumberMessage() {
}