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

TEST_CASE("2 column", "[ColumnTypeAtomVisitor]") {
    std::vector col1 = {integerColumn, integerColumn, integerColumn, integerColumn, integerColumn,
                        integerColumn, integerColumn, integerColumn, integerColumn, integerColumn};
    std::vector col2 = {realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn};
    ColumnTypeAtomVisitor visitor(2);

    for (int i = 0; i < col1.size(); i++) {
        ColumnType t1 = col1[i];
        visitor.process(0, t1);

        ColumnType t2 = col2[i];
        visitor.process(1, t2);
    }

    ColumnType type1 = visitor.columnType(0);
    REQUIRE(type1 == ColumnType::integerColumn);
    ColumnType type2 = visitor.columnType(1);
    REQUIRE(type2 == ColumnType::realColumn);
}

TEST_CASE("2 column with expandColumns to 10", "[ColumnTypeAtomVisitor]") {
    std::vector col1 = {integerColumn, integerColumn, integerColumn, integerColumn, integerColumn,
                        integerColumn, integerColumn, integerColumn, integerColumn, integerColumn};
    std::vector col2 = {realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn, realColumn};
    ColumnTypeAtomVisitor visitor(2);

    visitor.expandColumns(10);

    for (int i = 0; i < col1.size(); i++) {
        ColumnType t1 = col1[i];
        visitor.process(0, t1);

        ColumnType t2 = col2[i];
        visitor.process(1, t2);
    }

    ColumnType type1 = visitor.columnType(0);
    REQUIRE(type1 == ColumnType::integerColumn);
    ColumnType type2 = visitor.columnType(1);
    REQUIRE(type2 == ColumnType::realColumn);
}
