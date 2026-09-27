#include "QtUtil.h"
#include "math/Math.h"
#include <QLocale>
#include <QRegularExpression>

namespace dtp {

// If we ever added a runtime "change display language" feature (QLocale::setDefault()), this static would go stale until restart.
static const QLocale locale;
static const QRegularExpression trailingZero = QRegularExpression("0+$");
static const QRegularExpression trailingPoint = QRegularExpression("\\.$");

QString thousandsSeparatorInt(size32 s) {
    return locale.toString(static_cast<qlonglong>(s));
}

QString thousandsSeparator(double s) {
    if (s == DTP_DOUBLE_UNDEFINED) return QString("-");
    // Force fixed-point, up to 8 decimals, never scientific notation.
    QString fixed = locale.toString(s, 'f', 2);

    // Optionally, trim trailing zeros and dot, like 1234.000000 -> 1,234
    fixed.remove(trailingZero);
    fixed.remove(trailingPoint);
    return fixed;
}

}  // namespace dtp
