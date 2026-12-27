#include <iostream>
#include <thread>
#include <chrono>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"

#include "core/Preference.h"
#include "io/Directory.h"
#include "model/LoadException.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameLoader.h"

using namespace dtp;

static UserPreferenceListPtr showQuotesDisplayPref() {
    UserPreferenceListPtr prefList = stripQuotesPref();
    UserPreferencePtr displayPref =
        std::make_shared<UserPreference>(PREF_FIELD_SHOW_QUOTES, PREF_CAT_DISPLAY, "strip quotes from data", UserPreferenceType::Boolean);
    displayPref->setValue(false);
    prefList->addPreference(displayPref);
    return prefList;
}

static DataFrameMetadataPtr observedCnaMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(5);

    meta->setDelimiter(",");
    //"source","cancer","gene","mean_observed_prop","n"
    meta->setColumnType(0, characterColumn);  // source
    meta->setColumnType(1, characterColumn);  // cancer
    meta->setColumnType(2, characterColumn);  // gene
    meta->setColumnType(3, realColumn);       // mean_observed_prop
    meta->setColumnType(4, integerColumn);    // n
    return meta;
}

TEST_CASE("DataFrame get row", "[DataFrame]") {
    DataFramePtr df = loadSmallCsv();

    REQUIRE(df->rowCount() == 3);
    REQUIRE(df->columnCount() == 3);

    RowPtr row = std::make_shared<Row>();
    df->row(1, row);
    std::string_view nameCol = (*row)[0];
    REQUIRE(nameCol == "\"kathy\"");
    std::string_view ageCol = (*row)[1];
    REQUIRE(ageCol == "57");

    std::string_view cell = df->at(2, 1);
    REQUIRE(cell == "11");
}

TEST_CASE("DataFrame get cell", "[DataFrame]") {
    DataFramePtr df = loadSmallCsv();
    std::string_view cell = df->at(2, 1);

    REQUIRE(!cell.empty());
    REQUIRE(cell == "11");
    REQUIRE(df->name() == "small");
}

TEST_CASE("DataFrame at() out of bounds", "[DataFrame]") {
    DataFramePtr df = loadSmallCsv();

    // out-of-range col/row yields an empty view, same as a genuinely empty cell -
    // callers cannot distinguish "out of bounds" from "empty value" via at() alone
    REQUIRE(df->at(df->columnCount(), 0).empty());
    REQUIRE(df->at(0, df->rowCount()).empty());
}

TEST_CASE("double as string", "[DataFrame]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();

    DataFrameMetadataPtr meta = observedCnaMetadata();
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "observed_cna_40.csv";
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();
    // operator() returns the raw field text, unstripped
    std::string_view cell = (*df)(3, 1);

    // 0.0285714285714286 --> double, stored/returned as its original text
    REQUIRE(cell == "0.0285714285714286");
}

// loads a single-column fixture and returns the (row 0, col 0) value via DataFrame::at()
static std::string atOfSingleColumnFixture(const std::string& fileName) {
    UserPreferenceListPtr prefList = showQuotesDisplayPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / fileName;
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();
    return std::string(df->at(0, 0));
}

TEST_CASE("at() only strips genuinely matching quote pairs", "[DataFrame]") {
    UserPreferenceListPtr prefList = showQuotesDisplayPref();
    InputConversionPtr input = std::make_shared<InputConversion>();

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(2);
    meta->setDelimiter(",");
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "quote_edge_cases.csv";
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    REQUIRE(df->rowCount() == 3);

    // matched quotes - stripped
    REQUIRE(df->at(1, 0) == "kathy");
    // empty cell - does not throw, stays empty
    REQUIRE(df->at(1, 1) == "");
    // plain unquoted value - unaffected
    REQUIRE(df->at(1, 2) == "bob");

    // the remaining cases each need a dedicated fixture: MemoryMap's CSV parser
    // (FastParser.cpp) is RFC4180-compliant, so an opening quote with no matching
    // close makes it swallow everything - including subsequent delimiters/newlines -
    // up to the next quote character or EOF, which would corrupt a shared multi-row file

    // unbalanced quote (no closing quote at all) - left as-is, not corrupted
    REQUIRE(atOfSingleColumnFixture("quote_unbalanced.csv") == "\"hello");
    // mismatched quote characters (opens with ", ends with ') - left as-is
    REQUIRE(atOfSingleColumnFixture("quote_mismatched.csv") == "\"hello'");
    // lone quote character - left as-is, not stripped to empty
    REQUIRE(atOfSingleColumnFixture("quote_singlechar.csv") == "\"");
}

static void requireNotLoaded(const DataFrame& df) {
    REQUIRE_FALSE(df.isLoaded());
    REQUIRE(0 == df.rowCount());
    REQUIRE(0 == df.columnCount());
    REQUIRE(df.columnName(0).empty());
    REQUIRE(df.columnNames().empty());
    REQUIRE(df.at(0, 0).empty());
    REQUIRE(df(0, 0).empty());
    REQUIRE(0 == df.estimateColumnWidth(0));

    // a failed read clears old content, same as for a loaded frame
    std::vector<std::string_view> cells{"old"};
    REQUIRE_FALSE(df.row(0, cells));
    REQUIRE(cells.empty());
    const RowPtr row = std::make_shared<Row>();
    row->appendAtom("old");
    REQUIRE_FALSE(df.row(0, row));
    REQUIRE(0 == row->size());
}

TEST_CASE("DataFrame - new frame is not loaded and is empty", "[DataFrame]") {
    DataFrame df("not loaded", stripQuotesPref());
    requireNotLoaded(df);

    df.setMetadata(smallFileMetadata());
    requireNotLoaded(df);
}

TEST_CASE("DataFrame - isLoaded after successful load", "[DataFrame]") {
    DataFrame df(std::filesystem::path(REPO_DIR) / "data" / "small.csv", stripQuotesPref());
    df.setMetadata(smallFileMetadata());

    df.load();

    REQUIRE(df.isLoaded());
    REQUIRE(3 == df.rowCount());
    REQUIRE(3 == df.columnCount());
}

TEST_CASE("DataFrame - not loaded after failed load", "[DataFrame]") {
    DataFrame df(std::filesystem::path(REPO_DIR) / "data" / "does_not_exist.csv", stripQuotesPref());
    df.setMetadata(smallFileMetadata());

    REQUIRE_THROWS_AS(df.load(), LoadException);

    requireNotLoaded(df);
}

TEST_CASE("DataFrame - not loaded after cancelled load", "[DataFrame]") {
    DataFrame df(std::filesystem::path(REPO_DIR) / "data" / "small.csv", stripQuotesPref());
    df.setMetadata(smallFileMetadata());
    const std::atomic<bool> cancelRequested = true;

    REQUIRE_NOTHROW(df.load(&cancelRequested));

    requireNotLoaded(df);
}
