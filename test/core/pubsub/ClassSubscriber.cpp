#include "ClassSubscriber.h"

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

void ClassSubscriber::processText(const TextMessage& m) {
    textMessagesReceived++;
    lastText = m.data();
}

void ClassSubscriber::processNumber(const NumberMessage& m) {
    numberMessagesReceived++;
    lastNumber = m.data();
}

}  // namespace dtp
