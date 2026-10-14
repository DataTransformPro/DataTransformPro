#ifndef TEXTMESSAGE_H
#define TEXTMESSAGE_H
#include "core/Message.h"

#include <string>

namespace dtp {

static constexpr MessageId TEXT_ID = 1;

class TextMessage : public Message {
   public:
    explicit TextMessage(const std::string& msg);

    ~TextMessage() override = default;

    const std::string& data() const { return _data; }

    constexpr static MessageId typeId = TEXT_ID;

   private:
    std::string _data;
};

}  // namespace dtp

#endif
