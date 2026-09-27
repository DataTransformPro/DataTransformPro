#include "PreferenceUpdatedMessage.h"

namespace dtp {

PreferenceUpdatedMessage::PreferenceUpdatedMessage(const std::vector<UserPreferencePtr>& updatedPreferences) : _updatedPreferences(updatedPreferences) {
    setId(PREFERENCE_UPDATED_MESSAGE);
}

}  // namespace dtp
