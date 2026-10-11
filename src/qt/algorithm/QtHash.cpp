#include "QtHash.h"

namespace dtp {
QByteArray hashArray(const QTextDocument& doc) {
    // toHtml() exports all structures, styles, and inline resource metadata
    const QString richText = doc.toHtml();

    // Hash the resulting string byte array
    return QCryptographicHash::hash(richText.toUtf8(), QCryptographicHash::Sha256).toHex();
}

QString hashString(const QTextDocument& doc) {
    const QByteArray byteArray = hashArray(doc);
    return QString::fromUtf8(byteArray);
}
}  // namespace dtp