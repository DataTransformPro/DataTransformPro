#ifndef DTP_PREFERENCEHELPER_H
#define DTP_PREFERENCEHELPER_H
#include "model/UserPreferenceList.h"

namespace dtp {

UserPreferenceListPtr standardPreferences();

UserPreferenceListPtr globalPreferences();

UserPreferenceListPtr localPreferences();

// strip-quotes on and "," as the field delimiter - what the dataframe loading tests need
UserPreferenceListPtr stripQuotesPref();

}  // namespace dtp

#endif
