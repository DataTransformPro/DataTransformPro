#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include "helper/PreferenceHelper.h"
#include <QtTest/qtestcase.h>

#include <filesystem>

#include "core/Preference.h"
#include "model/dataframe/MemoryMap.h"

using namespace dtp;

static QString testDataPath(const char* name) {
    return QString::fromStdString((std::filesystem::path(REPO_DIR) / "data" / name).string());
}

TEST_CASE("read small CSV ignore header", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"), false);

    size64 columns = map.columnCount();
    size64 rows = map.rowCount();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 4);
}

TEST_CASE("read small CSV with header", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    size64 columns = map.columnCount();
    size64 rows = map.rowCount();
    std::vector<std::string> columnsNames = map.columnNames();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 3);
    REQUIRE(columnsNames.size() == expectedColumns);

    // "name","age","value"
    REQUIRE(columnsNames[0] == "name");
    REQUIRE(columnsNames[1] == "age");
    REQUIRE(columnsNames[2] == "value");
}

// last column of every row must not retain a trailing '\r' from a CRLF line ending
TEST_CASE("read small CRLF CSV with header", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small_crlf.csv"));

    size64 columns = map.columnCount();
    size64 rows = map.rowCount();
    std::vector<std::string> columnsNames = map.columnNames();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 3);
    REQUIRE(columnsNames.size() == expectedColumns);

    // "name","age","value" - header must not carry a trailing \r either
    REQUIRE(columnsNames[0] == "name");
    REQUIRE(columnsNames[1] == "age");
    REQUIRE(columnsNames[2] == "value");

    // last column of each data row is where a CRLF's '\r' would otherwise leak in
    for (size64 row = 0; row < rows; ++row) {
        const std::string_view value = map.at(2, row);
        REQUIRE(value.find('\r') == std::string_view::npos);
    }
    REQUIRE(map.at(2, 2) == "431.123");
}

// A file with no trailing newline is very common (e.g. hand-edited or produced by a tool that
// doesn't add a final line ending). lastColumnEnd() must not assume the byte before the file's
// end is always part of a line terminator and strip it - that would silently truncate the last
// character of the very last cell.
TEST_CASE("read CSV with no trailing newline does not truncate last cell", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("no_trailing_newline.csv"));

    size64 columns = map.columnCount();
    size64 rows = map.rowCount();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 3);

    // last row: "paul",25,431.123 - last cell's final digit must survive
    REQUIRE(map.at(2, 2) == "431.123");
}

// A Row's fields are std::string_views into MemoryMap's mmap'd buffer. Reloading the same
// MemoryMap (or destroying it) unmaps/rewrites that buffer, which would otherwise leave any
// previously-read Row holding dangling views - a silent use-after-free. Row must instead
// detect the buffer it was read from is gone and refuse to read through it.
TEST_CASE("Row detects its MemoryMap buffer was invalidated by a reload", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");
    MemoryMap map(prefList, meta);

    map.loadFile(testDataPath("small.csv"), true);

    RowPtr row = std::make_shared<Row>();
    REQUIRE(map.row(row, 0));
    REQUIRE(row->size() == 3);
    REQUIRE(row->isValid());
    //"serge",58,45.2
    REQUIRE(row->str(0) == "\"serge\"");

    // Reloading unmaps/rebuilds the buffer this row's fields point into.
    map.loadFile(testDataPath("small.csv"), true);

    REQUIRE_FALSE(row->isValid());
    // Every read accessor must refuse to touch the now-dangling views rather than returning
    // stale or corrupted data.
    REQUIRE(row->str(0).empty());
    REQUIRE(row->operator[](0).empty());
    REQUIRE(row->toQString().empty());
    REQUIRE(row->toString().empty());
}

TEST_CASE("read medium CSV with header", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 6;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("gen3_200.csv"));

    size64 columns = map.columnCount();
    size64 rows = map.rowCount();
    std::vector<std::string> actualColumnsNames = map.columnNames();
    REQUIRE(columns == expectedColumns);
    REQUIRE(rows == 200);
    REQUIRE(actualColumnsNames.size() == expectedColumns);

    std::vector<std::string> expectedColumnNames = {"id", "counter", "name", "date", "rbc", "color"};
    REQUIRE(expectedColumnNames == actualColumnsNames);
}

// add quotes
TEST_CASE("get row", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");
    MemoryMap map(prefList, meta);

    map.loadFile(testDataPath("small.csv"), true);

    std::vector<std::string_view> row;
    map.row(row, 0);
    REQUIRE(row.size() == 3);

    //"serge",58,45.2
    REQUIRE(row[0] == "\"serge\"");
    REQUIRE(row[1] == "58");
    REQUIRE(row[2] == "45.2");

    row.clear();
    map.row(row, 1);
    REQUIRE(row.size() == 3);

    //"kathy",57,11
    REQUIRE(row[0] == "\"kathy\"");
    REQUIRE(row[1] == "57");
    REQUIRE(row[2] == "11");

    row.clear();
    map.row(row, 2);
    REQUIRE(row.size() == 3);

    //"paul",25,431.123
    REQUIRE(row[0] == "\"paul\"");
    REQUIRE(row[1] == "25");
    REQUIRE(row[2] == "431.123");
}

// Regression test: readColumnNames() must only strip a genuinely matching leading/trailing
// quote pair, same as DataFrame::at() does for cell values - not remove every '"' anywhere
// in the name. header row: name,"say ""hi"" now",age has an embedded, non-wrapping quote
// pair in the middle of the second header that must survive untouched.
TEST_CASE("header with an embedded, non-wrapping quote is not corrupted", "[MemoryMap]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("header_embedded_quote.csv"));

    std::vector<std::string> columnsNames = map.columnNames();
    REQUIRE(columnsNames.size() == expectedColumns);
    REQUIRE(columnsNames[0] == "name");
    REQUIRE(columnsNames[1] == "say \"hi\" now");
    REQUIRE(columnsNames[2] == "age");
}
