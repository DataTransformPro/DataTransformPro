#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/ColumnStatistics.h"

using namespace dtp;

TEST_CASE("NumericStatistics - type", "[ColumnStatistics]") {
    NumericStatistics stats;

    REQUIRE(numericColumn == stats.type());
}

TEST_CASE("NumericStatistics - summaryRowCount is fixed", "[ColumnStatistics]") {
    const NumericStatistics stats;
    REQUIRE(7 == stats.summaryRowCount());
}

TEST_CASE("StringStatistics - type", "[ColumnStatistics]") {
    StringStatistics stats;

    REQUIRE(characterColumn == stats.type());
}

TEST_CASE("StringStatistics - summaryRowCount grows with common values", "[ColumnStatistics]") {
    StringStatistics stats;
    REQUIRE(5 == stats.summaryRowCount());

    stats.commonValues.push_back(CountedItem<std::string>("a", 3));
    stats.commonValues.push_back(CountedItem<std::string>("b", 2));

    REQUIRE(7 == stats.summaryRowCount());
}

TEST_CASE("CategoryStatistics - type", "[ColumnStatistics]") {
    CategoryStatistics stats;

    REQUIRE(categoryColumn == stats.type());
}

TEST_CASE("CategoryStatistics - summaryRowCount grows with labels", "[ColumnStatistics]") {
    CategoryStatistics stats;
    REQUIRE(3 == stats.summaryRowCount());

    stats.labels.push_back("red");
    stats.labels.push_back("green");
    stats.labels.push_back("blue");

    REQUIRE(6 == stats.summaryRowCount());
}

TEST_CASE("DateStatistics - type", "[ColumnStatistics]") {
    DateStatistics stats;

    REQUIRE(dateColumn == stats.type());
}

TEST_CASE("DateStatistics - summaryRowCount is fixed", "[ColumnStatistics]") {
    const DateStatistics stats;
    REQUIRE(4 == stats.summaryRowCount());
}

TEST_CASE("ColumnStatistics - type() dispatches virtually through base pointer", "[ColumnStatistics]") {
    ColumnStatisticsPtr numeric = std::make_shared<NumericStatistics>();
    ColumnStatisticsPtr string = std::make_shared<StringStatistics>();
    ColumnStatisticsPtr category = std::make_shared<CategoryStatistics>();
    ColumnStatisticsPtr date = std::make_shared<DateStatistics>();

    REQUIRE(numericColumn == numeric->type());
    REQUIRE(characterColumn == string->type());
    REQUIRE(categoryColumn == category->type());
    REQUIRE(dateColumn == date->type());
}

TEST_CASE("ColumnStatistics - base fields accessible and independent per instance", "[ColumnStatistics]") {
    NumericStatistics numeric;
    numeric.dataframe = generateId("df");
    numeric.column = 3;
    numeric.columnName = "amount";
    numeric.n = 100;

    StringStatistics string;

    REQUIRE(numeric.column == 3);
    REQUIRE(numeric.columnName == "amount");
    REQUIRE(numeric.n == 100);
    REQUIRE(string.column == DTP_SIZE32_UNDEFINED);
    REQUIRE(string.n == DTP_SIZE32_UNDEFINED);
}
