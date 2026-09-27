#ifndef DTP_THEMEUPDATEDMESSAGE_H
#define DTP_THEMEUPDATEDMESSAGE_H
#include "Theme.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

class ThemeUpdatedMessage : public Message {
    ThemePtr _theme;

   public:
    explicit ThemeUpdatedMessage(const ThemePtr& theme);
    ~ThemeUpdatedMessage() override = default;

    const ThemePtr& theme() const;

    static constexpr unsigned typeID = THEME_UPDATED_MESSAGE;

    ThemeUpdatedMessage(const ThemeUpdatedMessage&) = delete;
    ThemeUpdatedMessage(ThemeUpdatedMessage&&) noexcept = delete;
    ThemeUpdatedMessage& operator=(const ThemeUpdatedMessage&) = delete;
    ThemeUpdatedMessage& operator=(ThemeUpdatedMessage&&) noexcept = delete;
};

}  // namespace dtp

#endif
