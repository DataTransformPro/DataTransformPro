#include "ClassSubscriber.h"

#include <iostream>
#include <ostream>

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ClassSubscriber", LOG_FILE());

void ClassSubscriber::handleMessage(Message* msg) {
    if (msg == nullptr) {
        logger->error("PubSubMessage was null");
        return;
    }
    switch (msg->id()) {
        case TextMessage::typeId: {
            TextMessage* tm = dynamic_cast<TextMessage*>(msg);
            if (tm == nullptr) return;
            processText(tm);
            break;
        }
        case NumberMessage::typeId: {
            NumberMessage* nm = dynamic_cast<NumberMessage*>(msg);
            if (nm == nullptr) return;
            processNumber(nm);
            break;
        }
    }
}

void ClassSubscriber::processText(TextMessage*) {
    textMessagesReceived++;
    std::cout << "text Messages Received " << textMessagesReceived << std::endl;
}

void ClassSubscriber::processNumber(NumberMessage*) {
    numberMessagesReceived++;
    std::cout << "number Messages Received " << numberMessagesReceived << std::endl;
}

}  // namespace dtp
