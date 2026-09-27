#ifndef LOADHELPER_H
#define LOADHELPER_H
#include <chrono>
#include <filesystem>
#include <thread>
#include <catch2/catch_test_macros.hpp>

#include "helper/PreferenceHelper.h"
#include "io/Directory.h"
#include "model/convert/InputConversion.h"
#include "model/dataframe/DataFrameLoader.h"

namespace dtp {

// Poll until the loader completes; fail the test (rather than hang) if it never does
inline void waitForLoad(DataFrameLoader& loader, std::chrono::milliseconds timeout = std::chrono::seconds(30)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!loader.hasCompleted()) {
        if (std::chrono::steady_clock::now() >= deadline) {
            FAIL("DataFrameLoader did not complete within " << timeout.count() << " ms");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// data/small.csv: "name","age","value" header, rows serge/58/45.2, kathy/57/11, paul/25/431.123
inline DataFrameMetadataPtr smallFileMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);  // name
    meta->setColumnType(1, integerColumn);    // age
    meta->setColumnType(2, realColumn);       // value
    return meta;
}

// loads data/small.csv with the metadata above; fails the test if the load doesn't complete or fails
inline DataFramePtr loadSmallCsv() {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameMetadataPtr meta = smallFileMetadata();
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "small.csv";
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());

    return dfl.dataFrame();
}

}  // namespace dtp

#endif
