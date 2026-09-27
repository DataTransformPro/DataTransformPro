#include <QtTest/qtestcase.h>
#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include "helper/ScopedFileCleanup.h"
#include "model/convert/DateColumnConverter.h"
#include "model/dataframe/ColumnTypeAtomVisitor.h"
#include "model/dataframe/DataFrameMetadata.h"

using namespace dtp;

TEST_CASE("setupColumnTypes does not create new _columnTypes entries", "[DataFrameMetaData]") {
    size32 columns = 2;
    DataFrameMetadata meta(columns);

    // fake DF of 2 columns - double, string
    ColumnTypeAtomVisitor visitor(columns);
    visitor.process(0, realColumn);
    visitor.process(0, realColumn);
    visitor.process(1, characterColumn);
    visitor.process(1, characterColumn);
    meta.setupColumnTypes(visitor);

    REQUIRE(meta.columnType(0) == ColumnType::realColumn);
    REQUIRE(meta.columnType(1) == ColumnType::characterColumn);

    // non-existent columns, or bad indices
    REQUIRE(meta.columnType(columns + 1) == ColumnType::unknownColumn);
}

TEST_CASE("save and load", "[DataFrameMetaData]") {
    const char* FILE = "temp/dataFrameMetaData.json";
    const ScopedFileCleanup cleanup{FILE};  // removed even when a REQUIRE below fails
    nlohmann::ordered_json obj;

    DataFrameMetadata meta(2);
    meta.setDelimiter("|");
    meta.setHeader(true);

    meta.setColumnType(0, realColumn);
    meta.setColumnType(1, characterColumn);

    DateColumnConverterPtr converter1 = std::make_shared<DateColumnConverter>("col1", 0, "yyyy-MM-dd HH:mm:ss");
    DateColumnConverterPtr converter2 = std::make_shared<DateColumnConverter>("col2", 1, "yyyy/MM/dd");

    meta.setColumnConverter(0, converter1);
    meta.setColumnConverter(1, converter2);

    meta.save(obj);

    std::ofstream out(FILE);
    out << std::setw(4) << obj;
    out.close();

    // load
    std::ifstream f(FILE);
    nlohmann::ordered_json obj2 = nlohmann::json::parse(f);

    DataFrameMetadata meta2;

    meta2.load(obj2);

    REQUIRE(meta.delimiter() == meta2.delimiter());
    REQUIRE(meta.hasHeader() == meta2.hasHeader());

    // column tests
    REQUIRE(meta.columns() == meta2.columns());
    REQUIRE(meta.columnType(0) == meta2.columnType(0));
    REQUIRE(meta.columnType(1) == meta2.columnType(1));

    // converter tests
    REQUIRE(meta.columnConverters() == meta2.columnConverters());
    REQUIRE(meta.columnConverter(0)->cellType() == meta2.columnConverter(0)->cellType());
    REQUIRE(meta.columnConverter(0)->columnIndex() == meta2.columnConverter(0)->columnIndex());
    REQUIRE(meta.columnConverter(0)->columnName() == meta2.columnConverter(0)->columnName());

    REQUIRE(meta.columnConverter(1)->cellType() == meta2.columnConverter(1)->cellType());
    REQUIRE(meta.columnConverter(1)->columnIndex() == meta2.columnConverter(1)->columnIndex());
    REQUIRE(meta.columnConverter(1)->columnName() == meta2.columnConverter(1)->columnName());

}
