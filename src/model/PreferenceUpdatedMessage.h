#ifndef DTP_PREFERENCEUPDATEDMESSAGE_H
#define DTP_PREFERENCEUPDATEDMESSAGE_H
#include "UserPreference.h"
#include "core/Message.h"
#include "core/MessageTypes.h"

namespace dtp {

class PreferenceUpdatedMessage : public Message {
    std::vector<UserPreferencePtr> _updatedPreferences;

   public:
    explicit PreferenceUpdatedMessage(const std::vector<UserPreferencePtr>& updatedPreferences);
    ~PreferenceUpdatedMessage() override = default;

    const std::vector<UserPreferencePtr>& updatedPreferences() const {
        return _updatedPreferences;
    }

    static constexpr unsigned typeID = PREFERENCE_UPDATED_MESSAGE;

    PreferenceUpdatedMessage(const PreferenceUpdatedMessage&) = delete;
    PreferenceUpdatedMessage(PreferenceUpdatedMessage&&) noexcept = delete;
    PreferenceUpdatedMessage& operator=(const PreferenceUpdatedMessage&) = delete;
    PreferenceUpdatedMessage& operator=(PreferenceUpdatedMessage&&) noexcept = delete;
};

}  // namespace dtp

#endif
