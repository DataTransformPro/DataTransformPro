#include <catch2/catch_test_macros.hpp>

#include "core/DateParser.h"
#include "model/dataframe/Column.h"

using namespace dtp;

TEST_CASE("columnTypeToString covers every ColumnType", "[Column]") {
    REQUIRE(columnTypeToString(unknownColumn) == "Unknown");
    REQUIRE(columnTypeToString(booleanColumn) == "Boolean");
    REQUIRE(columnTypeToString(integerColumn) == "Integer");
    REQUIRE(columnTypeToString(realColumn) == "Real");
    REQUIRE(columnTypeToString(numericColumn) == "Numeric");
    REQUIRE(columnTypeToString(categoryColumn) == "Category");
    REQUIRE(columnTypeToString(characterColumn) == "Character");
    REQUIRE(columnTypeToString(dateColumn) == "Date");
    REQUIRE(columnTypeToString(mixedColumn) == "Mixed");
    REQUIRE(columnTypeToString(NAColumn) == "No Data");
}

TEST_CASE("columnTypeToQString matches columnTypeToString", "[Column]") {
    REQUIRE(columnTypeToQString(booleanColumn) == QString("Boolean"));
    REQUIRE(columnTypeToQString(dateColumn) == QString("Date"));
    REQUIRE(columnTypeToQString(NAColumn) == QString("No Data"));
}

TEST_CASE("QStringToColumnType round-trips every label produced by columnTypeToString", "[Column]") {
    const ColumnType types[] = {booleanColumn, integerColumn, realColumn,   numericColumn, categoryColumn,
                                characterColumn, dateColumn,  mixedColumn, NAColumn};
    for (ColumnType type : types) {
        REQUIRE(QStringToColumnType(columnTypeToQString(type)) == type);
    }
}

TEST_CASE("QStringToColumnType returns unknownColumn for an unrecognized label", "[Column]") {
    REQUIRE(QStringToColumnType(QString("not-a-real-label")) == unknownColumn);
    REQUIRE(QStringToColumnType(QString("")) == unknownColumn);
}

TEST_CASE("QStringToColumnType is case-sensitive (documented TODO)", "[Column]") {
    // Column.cpp itself flags this with "// TODO case insensitive?" - covering current
    // behaviour here so a future change to that behaviour is a deliberate, visible one.
    REQUIRE(QStringToColumnType(QString("boolean")) == unknownColumn);
    REQUIRE(QStringToColumnType(QString("BOOLEAN")) == unknownColumn);
}

TEST_CASE("determineColumnType treats empty and 'NA' text as NAColumn", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view(""), dateParser) == NAColumn);
    REQUIRE(determineColumnType(std::string_view("NA"), dateParser) == NAColumn);
    REQUIRE(determineColumnType(std::string_view("na"), dateParser) == NAColumn);
    REQUIRE(determineColumnType(std::string("NA"), dateParser) == NAColumn);
}

TEST_CASE("determineColumnType recognizes boolean tokens", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("true"), dateParser) == booleanColumn);
    REQUIRE(determineColumnType(std::string_view("FALSE"), dateParser) == booleanColumn);
    REQUIRE(determineColumnType(std::string_view("yes"), dateParser) == booleanColumn);
    REQUIRE(determineColumnType(std::string_view("n"), dateParser) == booleanColumn);
}

TEST_CASE("determineColumnType treats '1' and '0' as boolean, not integer", "[Column][determineColumnType]") {
    // looksBoolean() is checked before numeric parsing in determineColumnType(), so a single
    // "1"/"0" cell is classified as boolean rather than integer - documenting that ordering,
    // since it is easy to get backwards when reading Column.cpp.
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("1"), dateParser) == booleanColumn);
    REQUIRE(determineColumnType(std::string_view("0"), dateParser) == booleanColumn);
}

TEST_CASE("determineColumnType recognizes multi-digit integers", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("42"), dateParser) == integerColumn);
    REQUIRE(determineColumnType(std::string_view("-17"), dateParser) == integerColumn);
    REQUIRE(determineColumnType(std::string("12345"), dateParser) == integerColumn);
}

TEST_CASE("determineColumnType recognizes real numbers", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("3.14"), dateParser) == realColumn);
    REQUIRE(determineColumnType(std::string_view("-0.5"), dateParser) == realColumn);
}

TEST_CASE("determineColumnType recognizes dates", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("2025-02-25"), dateParser) == dateColumn);
}

TEST_CASE("determineColumnType falls back to character for everything else", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string_view("hello world"), dateParser) == characterColumn);
    REQUIRE(determineColumnType(std::string_view("12ab"), dateParser) == characterColumn);
}

TEST_CASE("determineColumnType string overload matches the string_view overload", "[Column][determineColumnType]") {
    DateParser dateParser;

    REQUIRE(determineColumnType(std::string("42"), dateParser) == determineColumnType(std::string_view("42"), dateParser));
    REQUIRE(determineColumnType(std::string("hello"), dateParser) == determineColumnType(std::string_view("hello"), dateParser));
}
