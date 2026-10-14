#ifndef CLASSSUBSCRIBER_H
#define CLASSSUBSCRIBER_H
#include "NumberMessage.h"
#include "TextMessage.h"
#include "core/ISubscriber.h"
#include "core/Message.h"

namespace dtp {

class ClassSubscriber : public ISubscriber {
   public:
    ClassSubscriber() = default;

    ~ClassSubscriber() override = default;

    void handleMessage(Message& msg) override;

    size_t textMessagesReceived = 0;
    size_t numberMessagesReceived = 0;

   private:
    void processText(const TextMessage& m);

    void processNumber(const NumberMessage& m);
};

}  // namespace dtp

#endif
