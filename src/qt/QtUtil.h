#ifndef DTP_QTUTIL_H
#define DTP_QTUTIL_H
#include <QtCore/QString>
#include <QtGui/QFont>
#include <string>

#include "core/Global.h"
#include "model/UserPreferenceList.h"

namespace dtp {

QString thousandsSeparatorInt(size32 s);

QString thousandsSeparator(double s);

// font from a family + size preference pair (PREF_CAT_DISPLAY); missing values come from fallback
QFont preferenceFont(const UserPreferenceListPtr& prefs, const std::string& familyField, const std::string& sizeField, const QFont& fallback);

}  // namespace dtp

#endif
