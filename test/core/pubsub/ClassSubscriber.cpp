#include "ClassSubscriber.h"

#include <iostream>
#include <ostream>

namespace dtp {

void ClassSubscriber::handleMessage(Message& msg) {
    switch (msg.id()) {
        case TextMessage::typeId: {
            const TextMessage& tm = dynamic_cast<const TextMessage&>(msg);
            processText(tm);
            break;
        }
        case NumberMessage::typeId: {
            const NumberMessage& nm = dynamic_cast<const NumberMessage&>(msg);
            processNumber(nm);
            break;
        }
    }
}

void ClassSubscriber::processText(const TextMessage&) {
    textMessagesReceived++;
    std::cout << "text Messages Received " << textMessagesReceived << std::endl;
}

void ClassSubscriber::processNumber(const NumberMessage&) {
    numberMessagesReceived++;
    std::cout << "number Messages Received " << numberMessagesReceived << std::endl;
}

}  // namespace dtp
