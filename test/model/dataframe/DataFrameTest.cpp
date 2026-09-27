#include <iostream>
#include <thread>
#include <chrono>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"

#include "core/Preference.h"
#include "io/Directory.h"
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
    meta->setColumnType(4, integerColumn);    // mean_observed_prop
    return meta;
}

void createBlock(DataFramePtr& df, std::vector<RowPtr>& rows) {
    UserPreferenceListPtr prefList = stripQuotesPref();

    RowPtr frane = std::make_shared<Row>();
    frane->appendAtom("frane");
    frane->appendAtom("25");
    frane->appendAtom("33.21");

    RowPtr claire = std::make_shared<Row>();
    claire->appendAtom("claire");
    claire->appendAtom("22");
    claire->appendAtom("76.907");
    rows.push_back(frane);
    rows.push_back(claire);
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

TEST_CASE("insertBlock", "[DataFrame]") {
    SKIP("editing is currently unsupported - MemoryMap::_copyOnWriteEnabled is false");

    // beginning (1), middle (2, after "kathy"), end (3)
    const size32 POS = GENERATE(1u, 2u, 3u);

    DataFramePtr df = loadSmallCsv();
    std::vector<RowPtr> rows;
    createBlock(df, rows);

    size32 added = df->insertBlock(POS, rows);
    REQUIRE(added == 2);
    REQUIRE(df->rowCount() == 5);

    REQUIRE(df->at(0, POS) == "frane");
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
