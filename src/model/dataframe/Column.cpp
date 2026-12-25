#include "Column.h"

#include <cctype>

#include "core/StrUtil.h"

namespace dtp {

static constexpr std::string_view UNKNOWN_LABEL = "Unknown";
static constexpr std::string_view BOOLEAN_LABEL = "Boolean";
static constexpr std::string_view INTEGER_LABEL = "Integer";
static constexpr std::string_view REAL_LABEL = "Real";
static constexpr std::string_view NUMERIC_LABEL = "Numeric";
static constexpr std::string_view CATEGORY_LABEL = "Category";
static constexpr std::string_view CHARACTER_LABEL = "Character";
static constexpr std::string_view DATE_LABEL = "Date";
static constexpr std::string_view MIXED_LABEL = "Mixed";
static constexpr std::string_view NA_LABEL = "No Data";

QString columnTypeToQString(ColumnType type) {
    return QString::fromStdString(columnTypeToString(type));
}

std::string columnTypeToString(ColumnType type) {
    switch (type) {
        case unknownColumn:
            return std::string(UNKNOWN_LABEL);
        case booleanColumn:
            return std::string(BOOLEAN_LABEL);
        case integerColumn:
            return std::string(INTEGER_LABEL);
        case realColumn:
            return std::string(REAL_LABEL);
        case numericColumn:
            return std::string(NUMERIC_LABEL);
        case categoryColumn:
            return std::string(CATEGORY_LABEL);
        case characterColumn:
            return std::string(CHARACTER_LABEL);
        case dateColumn:
            return std::string(DATE_LABEL);
        case mixedColumn:
            return std::string(MIXED_LABEL);
        case NAColumn:
            return std::string(NA_LABEL);
    }
    return std::string(UNKNOWN_LABEL);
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

static bool looksBoolean(std::string_view value) {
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
    // TODO int64
    if (strutil::parseNumber<double>(value)) return realColumn;

    if (dateParser.parse(value)) {
        return dateColumn;
    }
    return characterColumn;
}

}  // namespace dtp
