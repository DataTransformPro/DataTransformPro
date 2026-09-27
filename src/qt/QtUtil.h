#ifndef DTP_QTUTIL_H
#define DTP_QTUTIL_H
#include <QtCore/QString>

#include "core/Global.h"

namespace dtp {

QString thousandsSeparatorInt(size32 s);

QString thousandsSeparator(double s);

}  // namespace dtp

#endif
