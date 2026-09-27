#ifndef DTP_COLUMN_H
#define DTP_COLUMN_H
#include "core/DateParser.h"

#include <QString>
#include <string>
#include <string_view>

namespace dtp {
// the spaces are so it appears in centre of column - hack
inline const char* ROWNUM_HEADER = "   #";

// NOTE: the numeric values are historical/reserved. ColumnType is a plain discrete enum -
// compare/switch on it, never OR the values together as a bitmask.
enum ColumnType : uint8_t {
    unknownColumn = 0,
    booleanColumn = 1,
    integerColumn = 2,
    realColumn = 4,
    numericColumn = 6,
    categoryColumn = 8,
    characterColumn = 16,
    dateColumn = 24,
    mixedColumn = 32,
    NAColumn = 64
};

std::string columnTypeToString(ColumnType type);

QString columnTypeToQString(ColumnType type);

ColumnType QStringToColumnType(const QString& type);

ColumnType determineColumnType(std::string_view value, DateParser& dateParser);

ColumnType determineColumnType(const std::string& value, DateParser& dateParser);

}  // namespace dtp

#endif
