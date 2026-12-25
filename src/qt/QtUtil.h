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
QFont preferenceFont(const UserPreferenceListPtr& prefs, std::string_view familyField, std::string_view sizeField, const QFont& fallback);

}  // namespace dtp

#endif
