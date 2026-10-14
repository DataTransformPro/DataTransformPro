#include <QApplication>
#include <QtCore/qthread.h>
#include <catch2/catch_test_macros.hpp>
#include <regex>

#include "core/Preference.h"
#include "helper/PreferenceHelper.h"
#include "worker/DataFrameDataThread.h"

using namespace dtp;

TEST_CASE("Row Count Small No subscribers", "[DataFrameDataThread]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    std::filesystem::path p = std::filesystem::path(REPO_DIR) / "data" / "cnv_102.csv";
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(102);
    meta->setDelimiter(",");
    meta->setHeader(true);
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameDataThread th(p, input);
    DataFramePtr df = std::make_shared<DataFrame>(p, prefList);
    df->setMetadata(meta);
    th.setDataFrame(df);
    th.start();
    th.wait();
    REQUIRE(df->rowCount() == 20);
    REQUIRE(df->columnCount() == 102);  // no row Ids
}

TEST_CASE("Row Count Large", "[DataFrameDataThread]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    std::filesystem::path p = std::filesystem::path(REPO_DIR) / "data" / "mmc2.csv";
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(64);
    meta->setDelimiter(",");
    meta->setHeader(true);
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameDataThread th(p, input);
    DataFramePtr df = std::make_shared<DataFrame>(p, prefList);
    df->setMetadata(meta);
    th.setDataFrame(df);
    th.start();
    th.wait();

    REQUIRE(df->rowCount() == 11080);
    REQUIRE(df->columnCount() == 64);  // no row Id
}
