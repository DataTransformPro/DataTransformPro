#include "Column.h"

#include <cctype>

#include "core/StrUtil.h"

namespace dtp {

static constexpr const char* UNKNOWN_LABEL = "Unknown";
static constexpr const char* BOOLEAN_LABEL = "Boolean";
static constexpr const char* INTEGER_LABEL = "Integer";
static constexpr const char* REAL_LABEL = "Real";
static constexpr const char* NUMERIC_LABEL = "Numeric";
static constexpr const char* CATEGORY_LABEL = "Category";
static constexpr const char* CHARACTER_LABEL = "Character";
static constexpr const char* DATE_LABEL = "Date";
static constexpr const char* MIXED_LABEL = "Mixed";
static constexpr const char* NA_LABEL = "No Data";

QString columnTypeToQString(ColumnType type) {
    return QString::fromStdString(columnTypeToString(type));
}

std::string columnTypeToString(ColumnType type) {
    switch (type) {
        case unknownColumn:
            return UNKNOWN_LABEL;
        case booleanColumn:
            return BOOLEAN_LABEL;
        case integerColumn:
            return INTEGER_LABEL;
        case realColumn:
            return REAL_LABEL;
        case numericColumn:
            return NUMERIC_LABEL;
        case categoryColumn:
            return CATEGORY_LABEL;
        case characterColumn:
            return CHARACTER_LABEL;
        case dateColumn:
            return DATE_LABEL;
        case mixedColumn:
            return MIXED_LABEL;
        case NAColumn:
            return NA_LABEL;
    }
    return UNKNOWN_LABEL;
}

// TODO case insensitive?
ColumnType QStringToColumnType(const QString& type) {
    if (type == BOOLEAN_LABEL) return booleanColumn;
    if (type == INTEGER_LABEL) return integerColumn;
    if (type == REAL_LABEL) return realColumn;
    if (type == NUMERIC_LABEL) return numericColumn;
    if (type == CATEGORY_LABEL) return categoryColumn;
    if (type == CHARACTER_LABEL) return characterColumn;
    if (type == DATE_LABEL) return dateColumn;
    if (type == MIXED_LABEL) return mixedColumn;
    if (type == NA_LABEL) return NAColumn;
    return unknownColumn;
}

bool looksBoolean(std::string_view value) {
    static constexpr std::string_view TRUTHY[] = {"true", "t", "yes", "y", "1"};
    static constexpr std::string_view FALSY[] = {"false", "f", "no", "n", "0"};
    for (auto v : TRUTHY)
        if (strutil::equalsIgnoreCase(value, v)) return true;
    for (auto v : FALSY)
        if (strutil::equalsIgnoreCase(value, v)) return true;
    return false;
}

// per-cell classification only - date/category detection needs column-level context
// (format guessing across rows, cardinality) and is handled elsewhere.
ColumnType determineColumnType(std::string_view value, DateParser& dateParser) {
    if (value.empty() || strutil::equalsIgnoreCase(value, "NA")) return NAColumn;
    if (looksBoolean(value)) return booleanColumn;
    if (strutil::parseNumber<int>(value)) return integerColumn;
    // TODO long
    if (strutil::parseNumber<double>(value)) return realColumn;

    if (dateParser.parse(value)) {
        return dateColumn;
    }
    return characterColumn;
}

ColumnType determineColumnType(const std::string& value, DateParser& dateParser) {
    return determineColumnType(std::string_view(value), dateParser);
}

}  // namespace dtp
