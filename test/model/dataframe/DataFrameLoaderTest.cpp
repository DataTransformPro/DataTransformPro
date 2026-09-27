#include <iostream>
#include <catch2/catch_test_macros.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"

#include "catch2/matchers/catch_matchers.hpp"
#include <filesystem>
#include "TestSubscriber.h"
#include "core/Preference.h"
#include "io/Directory.h"
#include "model/dataframe/DataFrameLoader.h"
#include "worker/StatisticsThread.h"

using namespace dtp;

TEST_CASE("DataFrameLoader load small", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "small.csv";

    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    REQUIRE(dfl.hasCompleted() == true);
    REQUIRE(df->rowCount() == 3);
}

TEST_CASE("DataFrameLoader load biobank", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(9);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "participant.csv";

    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    REQUIRE(dfl.hasCompleted() == true);
    REQUIRE(df->rowCount() == 9);
}

TEST_CASE("DataFrameLoader dataThread exposes the underlying worker thread", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "small.csv";

    DataFrameLoader dfl(path, meta, prefList, input);

    REQUIRE(dfl.dataThread() != nullptr);
    // not yet failed/spawned
    REQUIRE(dfl.loadFailed() == false);
}

TEST_CASE("DataFrameLoader setCompleted marks the loader complete directly", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "small.csv";

    DataFrameLoader dfl(path, meta, prefList, input);

    REQUIRE(dfl.hasCompleted() == false);
    dfl.setCompleted();
    REQUIRE(dfl.hasCompleted() == true);
}

TEST_CASE("DataFrameLoader loadFailed is true when the underlying load throws", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "does_not_exist.csv";

    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    REQUIRE(dfl.loadFailed() == true);
}

TEST_CASE("DataFrameLoader dataFrameThreadFinished marks complete and publishes DataFrameLoadedMessage", "[DataFrameLoader]") {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "small.csv";

    // build a fully loaded DataFrame synchronously, independent of the loader under test
    DataFrameDataThread thread(path, input);
    DataFramePtr df = std::make_shared<DataFrame>(path, prefList);
    df->setMetadata(meta);
    thread.setDataFrame(df);
    thread.start();
    thread.wait();

    DataFrameLoader dfl(path, meta, prefList, input);
    TestSubscriber subscriber;

    REQUIRE(dfl.hasCompleted() == false);
    dfl.dataFrameThreadFinished(df);

    REQUIRE(dfl.hasCompleted() == true);
    REQUIRE(subscriber._rows == df->rowCount());
    REQUIRE(subscriber._columns == df->columnCount());
}
