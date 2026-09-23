#include "PreferenceUpdatedMessage.h"

PreferenceUpdatedMessage::PreferenceUpdatedMessage(const std::vector<UserPreferencePtr>& updatedPreferences) : _updatedPreferences(updatedPreferences) {
    setId(PREFERENCE_UPDATED_MESSAGE);
}
