#ifndef TEXTMESSAGE_H
#define TEXTMESSAGE_H
#include "core/Message.h"

#include <string>

namespace dtp {

// test-only ids, well outside the production MessageTypeID range
inline constexpr MessageId TEXT_ID = 9001;

class TextMessage : public Message {
   public:
    explicit TextMessage(const std::string& msg);

    ~TextMessage() override = default;

    const std::string& data() const {
        return _data;
    }

    constexpr static MessageId typeId = TEXT_ID;

   private:
    std::string _data;
};

}  // namespace dtp

#endif
