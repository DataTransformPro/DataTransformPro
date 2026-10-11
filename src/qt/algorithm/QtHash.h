#ifndef DTP_QTHASH_H
#define DTP_QTHASH_H
#include <QTextDocument>
#include <QCryptographicHash>

namespace dtp {

QByteArray hashArray(const QTextDocument& doc);

QString hashString(const QTextDocument& doc);
}  // namespace dtp

#endif
