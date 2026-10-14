#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/Column.h"
#include "model/dataframe/ColumnTypeAtomVisitor.h"

using namespace dtp;

TEST_CASE("100% integer column", "[ColumnTypeAtomVisitor]") {
    std::vector types = {integerColumn, integerColumn, integerColumn, integerColumn, integerColumn,
                         integerColumn, integerColumn, integerColumn, integerColumn, integerColumn};
    ColumnTypeAtomVisitor visitor(1);

    for (auto type : types) {
        visitor.process(0, type);
    }

    ColumnType t = visitor.columnType(0);
    REQUIRE(t == ColumnType::integerColumn);
}

TEST_CASE("70% integer column", "[ColumnTypeAtomVisitor]") {
    std::vector types = {characterColumn, characterColumn, characterColumn, integerColumn, integerColumn,
                         integerColumn,   integerColumn,   integerColumn,   integerColumn, integerColumn};
    ColumnTypeAtomVisitor visitor(1);

    for (auto type : types) {
        visitor.process(0, type);
    }

    ColumnType t = visitor.columnType(0);
    REQUIRE(t == ColumnType::integerColumn);
}

TEST_CASE("mostly string column", "[ColumnTypeAtomVisitor]") {
    std::vector types = {characterColumn, integerColumn,   characterColumn, characterColumn, characterColumn,
                         characterColumn, characterColumn, characterColumn, characterColumn, characterColumn};
    ColumnTypeAtomVisitor visitor(1);

    for (auto type : types) {
        visitor.process(0, type);
    }

    ColumnType t = visitor.columnType(0);
    REQUIRE(t == ColumnType::characterColumn);
}

TEST_CASE("random types column", "[ColumnTypeAtomVisitor]") {
    std::vector types = {characterColumn, integerColumn,   characterColumn, integerColumn, characterColumn,
                         booleanColumn,   characterColumn, characterColumn, booleanColumn, realColumn};
    ColumnTypeAtomVisitor visitor(1);

    for (auto type : types) {
        visitor.process(0, type);
    }

    ColumnType t = visitor.columnType(0);
    REQUIRE(t == ColumnType::characterColumn);
}

// feeds 10 integers into column 0 and 10 reals into column 1
static void processTwoColumns(ColumnTypeAtomVisitor& visitor) {
    for (size_t i = 0; i < 10; i++) {
        visitor.process(0, integerColumn);
        visitor.process(1, realColumn);
    }
}

TEST_CASE("2 column", "[ColumnTypeAtomVisitor]") {
    ColumnTypeAtomVisitor visitor(2);

    processTwoColumns(visitor);

    REQUIRE(visitor.columnType(0) == ColumnType::integerColumn);
    REQUIRE(visitor.columnType(1) == ColumnType::realColumn);
}

TEST_CASE("2 column with expandColumns to 10", "[ColumnTypeAtomVisitor]") {
    ColumnTypeAtomVisitor visitor(2);

    visitor.expandColumns(10);
    REQUIRE(visitor.columns() == 10);

    processTwoColumns(visitor);
    visitor.process(9, booleanColumn);

    REQUIRE(visitor.columnType(0) == ColumnType::integerColumn);
    REQUIRE(visitor.columnType(1) == ColumnType::realColumn);
    // expanded columns start with zero counts and are counted independently
    REQUIRE(visitor.columnType(2) == ColumnType::unknownColumn);
    REQUIRE(visitor.columnType(9) == ColumnType::booleanColumn);
}
