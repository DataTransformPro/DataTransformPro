#ifndef TEXTMESSAGE_H
#define TEXTMESSAGE_H
#include "core/Message.h"

#include <string>

static constexpr MessageId TEXT_ID = 1;

class TextMessage : public Message {
   public:
    explicit TextMessage(const std::string& msg);

    ~TextMessage() override;

    constexpr static MessageId typeId = TEXT_ID;

   private:
    std::string _data;
};

#endif