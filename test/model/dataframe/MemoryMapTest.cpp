#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include "helper/PreferenceHelper.h"
#include <QtTest/qtestcase.h>

#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>

#include "core/Preference.h"
#include "helper/ScopedFileCleanup.h"
#include "model/dataframe/MemoryMap.h"

using namespace dtp;

static QString testDataPath(const char* name) {
    return QString::fromStdString((std::filesystem::path(REPO_DIR) / "data" / name).string());
}

TEST_CASE("loadFile without header counts the header line as a data row", "[MemoryMap][loadFile][header]") {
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

TEST_CASE("loadFile with header reads column names and excludes the header from rowCount", "[MemoryMap][loadFile][header]") {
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
TEST_CASE("loadFile strips the trailing CR from the header and last cells of CRLF rows", "[MemoryMap][loadFile][crlf]") {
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
TEST_CASE("loadFile keeps the last cell intact when the file has no trailing newline", "[MemoryMap][loadFile]") {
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
TEST_CASE("Row detects its MemoryMap buffer was invalidated by a reload", "[MemoryMap][Row]") {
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

TEST_CASE("loadFile reads every row and column name of a medium CSV", "[MemoryMap][loadFile][header]") {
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

TEST_CASE("row(vector) returns raw cells with quotes preserved", "[MemoryMap][row][quotes]") {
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
TEST_CASE("header with an embedded non-wrapping quote is not corrupted", "[MemoryMap][header][quotes]") {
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

TEST_CASE("loadFile fails cleanly for a nonexistent path", "[MemoryMap][loadFile]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    const bool loaded = map.loadFile(testDataPath("does_not_exist.csv"));

    REQUIRE_FALSE(loaded);
    REQUIRE(map.rowCount() == 0);
    REQUIRE(map.columnCount() == 0);
}

// A pre-set cancel flag stops buildIndexes() at its first poll (row 0), after the header has
// been parsed - the cancelled load must still leave the map fully empty, header names included.
TEST_CASE("loadFile cancelled before indexing returns false and leaves the map empty", "[MemoryMap][loadFile][cancel]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);

    const std::atomic<bool> cancelRequested{true};
    REQUIRE_FALSE(map.loadFile(testDataPath("gen3_200.csv"), true, &cancelRequested));
    REQUIRE(map.rowCount() == 0);
    REQUIRE(map.columnCount() == 0);
    REQUIRE(map.columnNames().empty());
}

// A cancelled reload must not leave the previous load's rows or columns behind.
TEST_CASE("loadFile cancelled after a successful load clears the previous contents", "[MemoryMap][loadFile][cancel]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(testDataPath("gen3_200.csv")));
    REQUIRE(map.rowCount() == 200);

    const std::atomic<bool> cancelRequested{true};
    REQUIRE_FALSE(map.loadFile(testDataPath("gen3_200.csv"), true, &cancelRequested));
    REQUIRE(map.rowCount() == 0);
    REQUIRE(map.columnCount() == 0);
    REQUIRE(map.columnNames().empty());
}

// data/empty.csv is a header-only file (the small.csv header with no data rows), not a
// zero-byte file. _maxColumns is only updated in the per-data-row loop in buildIndexes(),
// which never runs here, so columnCount() falls back to the parsed header names - it must
// agree with columnNames().size() rather than reporting 0.
TEST_CASE("loadFile on a header-only file reports column names and zero rows", "[MemoryMap][loadFile][header]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    const bool loaded = map.loadFile(testDataPath("empty.csv"));

    REQUIRE(loaded);
    REQUIRE(map.rowCount() == 0);
    REQUIRE(map.columnCount() == 3);
    REQUIRE(map.columnNames() == std::vector<std::string>{"name", "age", "value"});
}

TEST_CASE("isDirty is false immediately after loading (copy-on-write is not yet enabled)", "[MemoryMap][isDirty]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    REQUIRE_FALSE(map.isDirty());
}

TEST_CASE("columnName returns the empty string for an out-of-bounds index", "[MemoryMap][columnName][bounds]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    REQUIRE(map.columnName(0) == "name");
    REQUIRE(map.columnName(99).empty());
}

TEST_CASE("at returns an empty view for an out-of-bounds row or column", "[MemoryMap][at][bounds]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    REQUIRE(map.at(0, 99).empty());
    REQUIRE(map.at(99, 0).empty());
    REQUIRE(map.at2(99, 0).isEmpty());
}

TEST_CASE("at2 returns the same content as at but as a QString", "[MemoryMap][at]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    REQUIRE(map.at2(0, 0) == QString("\"serge\""));
    REQUIRE(map.at2(1, 0) == QString("58"));
}

TEST_CASE("row(vector) returns false for an out-of-bounds row index", "[MemoryMap][row][bounds]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    std::vector<std::string_view> row{"leftover"};
    REQUIRE_FALSE(map.row(row, 99));
    // row is still cleared even though the lookup failed
    REQUIRE(row.empty());
}

TEST_CASE("row(RowPtr) returns false for an out-of-bounds row index", "[MemoryMap][row][bounds]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    RowPtr row = std::make_shared<Row>();
    REQUIRE_FALSE(map.row(row, 99));
}

TEST_CASE("estimateColumnWidth reflects the widest sampled value in a column", "[MemoryMap][estimateColumnWidth]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("small.csv"));

    // column 2 ("value"): "45.2", "11", "431.123" - widest is "431.123" (7 chars)
    REQUIRE(map.estimateColumnWidth(2) == 7);
}

TEST_CASE("estimateColumnWidth is 0 for a header-only file", "[MemoryMap][estimateColumnWidth]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    map.loadFile(testDataPath("empty.csv"));

    REQUIRE(map.estimateColumnWidth(0) == 0);
}

TEST_CASE("loadFile with a tab delimiter splits header and cells on tabs", "[MemoryMap][loadFile][tsv]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 5;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter("\t");

    MemoryMap map(prefList, meta);
    const bool loaded = map.loadFile(testDataPath("sample_1.tsv"));

    REQUIRE(loaded);
    REQUIRE(map.columnCount() == expectedColumns);
    std::vector<std::string> columnNames = map.columnNames();
    REQUIRE(columnNames[0] == "Hugo_Symbol");
    REQUIRE(columnNames[4] == "bcr_patient_barcode");
    REQUIRE(map.at(0, 0) == "TP53");
}

// Column boundaries are not indexed - every at()/row() re-parses the row from its start
// offset. The re-parse must honour quoting exactly as the load-time parse did: a quoted
// delimiter is not a column break, and a quoted newline does not end the row.
TEST_CASE("at and row re-parse quoted delimiters and newlines within a row", "[MemoryMap][at][row][quotes]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    size32 expectedColumns = 3;
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(expectedColumns);
    meta->setDelimiter(",");

    MemoryMap map(prefList, meta);
    REQUIRE(map.loadFile(testDataPath("quoted_delimiter_newline.csv")));

    REQUIRE(map.rowCount() == 3);
    REQUIRE(map.columnCount() == expectedColumns);

    REQUIRE(map.at(1, 0) == "\"a,b\"");
    REQUIRE(map.at(2, 0) == "10");
    REQUIRE(map.at(1, 1) == "\"line1\nline2\"");
    REQUIRE(map.at(2, 1) == "20");

    std::vector<std::string_view> row;
    REQUIRE(map.row(row, 2));
    REQUIRE(row.size() == 3);
    REQUIRE(row[0] == "3");
    REQUIRE(row[1] == "\"say \"\"x\"\"\"");
    REQUIRE(row[2] == "30");
}

TEST_CASE("serializeFieldStd leaves a plain value unchanged", "[MemoryMap][serializeFieldStd]") {
    std::string value = "hello";
    serializeFieldStd(value);
    REQUIRE(value == "hello");
}

TEST_CASE("serializeFieldStd quotes a value containing a comma", "[MemoryMap][serializeFieldStd]") {
    std::string value = "a,b";
    serializeFieldStd(value);
    REQUIRE(value == "\"a,b\"");
}

TEST_CASE("serializeFieldStd quotes and doubles an embedded double quote", "[MemoryMap][serializeFieldStd]") {
    std::string value = "say \"hi\"";
    serializeFieldStd(value);
    REQUIRE(value == "\"say \"\"hi\"\"\"");
}

TEST_CASE("serializeFieldStd quotes a value containing CR or LF", "[MemoryMap][serializeFieldStd]") {
    std::string withLf = "line1\nline2";
    serializeFieldStd(withLf);
    REQUIRE(withLf == "\"line1\nline2\"");

    std::string withCr = "line1\rline2";
    serializeFieldStd(withCr);
    REQUIRE(withCr == "\"line1\rline2\"");
}

TEST_CASE("serializeFieldStd leaves an empty value unchanged", "[MemoryMap][serializeFieldStd]") {
    std::string value;
    serializeFieldStd(value);
    REQUIRE(value.empty());
}

// -- Sparse row index (_rowStride) --

TEST_CASE("loadFile keeps every row indexed for a file shorter than the stride sample", "[MemoryMap][loadFile][stride]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(testDataPath("small.csv")));
    REQUIRE(map.rowStride() == 1);
}

// gen3_200.csv: 200 short rows (~43 bytes) - sparse index, so most rows sit between
// checkpoints and are found by parsing forward. Every row must still match the file's own line.
TEST_CASE("loadFile with short rows uses a sparse index and still finds every row", "[MemoryMap][loadFile][stride]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(testDataPath("gen3_200.csv")));

    REQUIRE(map.rowStride() > 1);
    REQUIRE(map.rowStride() <= 16);
    REQUIRE(map.rowCount() == 200);

    std::ifstream in(testDataPath("gen3_200.csv").toStdString());
    std::string line;
    std::getline(in, line);  // header
    for (size64 r = 0; r < map.rowCount(); ++r) {
        REQUIRE(std::getline(in, line));
        std::vector<std::string_view> row;
        REQUIRE(map.row(row, r));
        std::string joined;
        for (size64 c = 0; c < row.size(); ++c) {
            if (c > 0) joined += ',';
            joined += row[c];
        }
        REQUIRE(joined == line);
    }
}

// Skipping from a checkpoint to a later row must parse - not scan for '\n' - since a quoted
// field may span lines. Short rows force a sparse index; every 7th row has an embedded newline.
TEST_CASE("sparse index skips rows containing quoted newlines correctly", "[MemoryMap][stride][quotes]") {
    const std::filesystem::path path = std::filesystem::path("temp") / "memorymap_stride_newlines.csv";
    const ScopedFileCleanup cleanup{path};
    constexpr size64 ROWS = 150;
    {
        std::ofstream out(path, std::ios::binary);
        REQUIRE(out);
        out << "id,text\n";
        for (size64 r = 0; r < ROWS; ++r) out << r << (r % 7 == 0 ? ",\"a\nb\"\n" : ",x\n");
    }

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(2);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(QString::fromStdString(path.string())));

    REQUIRE(map.rowStride() > 1);
    REQUIRE(map.rowCount() == ROWS);
    for (size64 r = 0; r < ROWS; ++r) {
        REQUIRE(map.at(0, r) == std::to_string(r));
        REQUIRE(map.at(1, r) == (r % 7 == 0 ? "\"a\nb\"" : "x"));
    }
}

TEST_CASE("loadFile with wide rows indexes every row", "[MemoryMap][loadFile][stride]") {
    const std::filesystem::path path = std::filesystem::path("temp") / "memorymap_stride_wide.csv";
    const ScopedFileCleanup cleanup{path};
    constexpr size64 ROWS = 120;
    const std::string wide(600, 'w');
    {
        std::ofstream out(path, std::ios::binary);
        REQUIRE(out);
        out << "id,text\n";
        for (size64 r = 0; r < ROWS; ++r) out << r << ',' << wide << '\n';
    }

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(2);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(QString::fromStdString(path.string())));

    REQUIRE(map.rowStride() == 1);
    REQUIRE(map.rowCount() == ROWS);
    REQUIRE(map.at(0, ROWS - 1) == std::to_string(ROWS - 1));
    REQUIRE(map.at(1, ROWS - 1) == wide);
}

// -- Row cursor (locateRow) --

// The cursor is thread_local, shared by every MemoryMap on the thread - interleaved reads from
// two maps must never be served from the other map's cursor.
TEST_CASE("at on interleaved MemoryMaps never reads through the other map's cursor", "[MemoryMap][at][cursor]") {
    DataFrameMetadataPtr smallMeta = std::make_shared<DataFrameMetadata>(3);
    smallMeta->setDelimiter(",");
    MemoryMap smallMap(stripQuotesPref(), smallMeta);
    REQUIRE(smallMap.loadFile(testDataPath("small.csv")));

    DataFrameMetadataPtr genMeta = std::make_shared<DataFrameMetadata>(6);
    genMeta->setDelimiter(",");
    MemoryMap genMap(stripQuotesPref(), genMeta);
    REQUIRE(genMap.loadFile(testDataPath("gen3_200.csv")));

    REQUIRE(smallMap.at(0, 1) == "\"kathy\"");
    REQUIRE(genMap.at(0, 1) == "2");
    REQUIRE(smallMap.at(0, 1) == "\"kathy\"");
    REQUIRE(genMap.at(1, 1) == "2053");
}

TEST_CASE("at after a reload does not reuse the cursor from the previous file", "[MemoryMap][at][cursor]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);

    REQUIRE(map.loadFile(testDataPath("gen3_200.csv")));
    REQUIRE(map.at(0, 1) == "2");

    REQUIRE(map.loadFile(testDataPath("small.csv")));
    REQUIRE(map.at(0, 1) == "\"kathy\"");
}

// Backwards and jumping access can't continue on from the cursor and must fall back to the
// row's checkpoint - every row must still match the forward read.
TEST_CASE("at returns the same cells reading rows backwards and jumping as reading forwards", "[MemoryMap][at][cursor][stride]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    MemoryMap map(stripQuotesPref(), meta);
    REQUIRE(map.loadFile(testDataPath("gen3_200.csv")));
    REQUIRE(map.rowStride() > 1);

    std::vector<std::string> forward;
    for (size64 r = 0; r < map.rowCount(); ++r) forward.emplace_back(map.at(0, r));

    for (size64 r = map.rowCount(); r-- > 0;) REQUIRE(map.at(0, r) == forward[r]);

    // forward jumps both shorter and longer than the stride
    for (size64 r = 0; r < map.rowCount(); r += 3) REQUIRE(map.at(0, r) == forward[r]);
    for (size64 r = 0; r < map.rowCount(); r += 37) REQUIRE(map.at(0, r) == forward[r]);
    for (size64 r = 0; r < map.rowCount(); ++r) REQUIRE(forward[r] == std::to_string(r + 1));
}
