#include "QtUtil.h"
#include "core/Preference.h"
#include "math/Math.h"
#include <QLocale>
#include <QRegularExpression>

namespace dtp {

// If we ever added a runtime "change display language" feature (QLocale::setDefault()), this static would go stale until restart.
static const QLocale locale;
static const QRegularExpression trailingZero = QRegularExpression("0+$");
// built from the locale's decimal point so comma-decimal locales (de_DE: "1.234,00") trim too
static const QRegularExpression trailingPoint = QRegularExpression(QRegularExpression::escape(locale.decimalPoint()) + "$");

QString thousandsSeparatorInt(size32 s) {
    return locale.toString(static_cast<qlonglong>(s));
}

QString thousandsSeparator(double s) {
    if (isUndefined(s)) return QString("-");
    // Force fixed-point, 2 decimals, never scientific notation.
    QString fixed = locale.toString(s, 'f', 2);

    // trim trailing zeros and decimal point, like 1234.00 -> 1,234 and 1234.50 -> 1,234.5
    fixed.remove(trailingZero);
    fixed.remove(trailingPoint);
    return fixed;
}

QFont preferenceFont(const UserPreferenceListPtr& prefs, const std::string& familyField, const std::string& sizeField, const QFont& fallback) {
    QFont font = fallback;
    if (prefs == nullptr) return font;

    const UserPreferencePtr family = prefs->preference(PREF_CAT_DISPLAY, familyField);
    if (family != nullptr && !family->value().empty()) font.setFamily(QString::fromStdString(family->value()));

    const UserPreferencePtr size = prefs->preference(PREF_CAT_DISPLAY, sizeField);
    const int pointSize = size != nullptr ? size->valueAsInt() : 0;
    if (pointSize > 0) font.setPointSize(pointSize);
    return font;
}

}  // namespace dtp
