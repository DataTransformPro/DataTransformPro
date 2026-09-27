#include <catch2/catch_test_macros.hpp>
#include <QtTest/qtestcase.h>

#include "qt/FilterTable.h"

using namespace dtp;

using dtp::FilterTable;

TEST_CASE("FilterTable - stores column headers", "[FilterTable]") {
    FilterTable table({"name", "age", "value"});

    REQUIRE(table.columnCount() == 3);
    REQUIRE(table.header(0) == "name");
    REQUIRE(table.header(1) == "age");
    REQUIRE(table.header(2) == "value");
}

TEST_CASE("FilterTable - columnCount matches number of columns given", "[FilterTable]") {
    FilterTable table({"a", "b"});

    REQUIRE(table.columnCount() == 2);
}

TEST_CASE("FilterTable - filterValue defaults to empty string", "[FilterTable]") {
    FilterTable table({"name", "age"});

    REQUIRE(table.filterValue(0) == QString());
    REQUIRE(table.filterValue(1) == QString());
}

TEST_CASE("FilterTable - setFilterValue then filterValue round trips", "[FilterTable]") {
    FilterTable table({"name", "age"});

    table.setFilterValue(0, "serge");
    table.setFilterValue(1, "58");

    REQUIRE(table.filterValue(0) == "serge");
    REQUIRE(table.filterValue(1) == "58");
}

TEST_CASE("FilterTable - setFilterValue out of range is a no-op", "[FilterTable]") {
    FilterTable table({"name"});

    table.setFilterValue(5, "ignored");

    REQUIRE(table.filterValue(0) == QString());
}

TEST_CASE("FilterTable - filterValue out of range returns empty string", "[FilterTable]") {
    FilterTable table({"name"});

    REQUIRE(table.filterValue(5) == QString());
}

TEST_CASE("FilterTable - clearValues resets previously set values", "[FilterTable]") {
    FilterTable table({"name", "age"});
    table.setFilterValue(0, "serge");
    table.setFilterValue(1, "58");

    table.clearValues();

    REQUIRE(table.filterValue(0) == QString());
    REQUIRE(table.filterValue(1) == QString());
}
