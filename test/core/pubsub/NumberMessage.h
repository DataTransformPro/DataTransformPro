#ifndef NUMBERMESSAGE_H
#define NUMBERMESSAGE_H
#include "core/Message.h"

namespace dtp {

// test-only id, well outside the production MessageTypeID range
inline constexpr MessageId NUMBER_ID = 9002;

class NumberMessage : public Message {
   public:
    explicit NumberMessage(int n);

    ~NumberMessage() override = default;

    int data() const {
        return _data;
    }

    static constexpr MessageId typeId = NUMBER_ID;

   private:
    int _data;
};

}  // namespace dtp

#endif
