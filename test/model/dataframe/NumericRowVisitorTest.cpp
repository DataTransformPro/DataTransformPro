#include <catch2/catch_test_macros.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"
#include "helper/ScopedFileCleanup.h"

#include <thread>
#include <chrono>
#include "core/Preference.h"
#include <fstream>

#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameLoader.h"
#include "model/dataframe/NumericRowVisitor.h"

using namespace dtp;

TEST_CASE("Mean Column Visitor", "[Visitor]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);  // name
    meta->setColumnType(1, integerColumn);    // age
    meta->setColumnType(2, realColumn);       // value

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "small.csv";
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    const std::shared_ptr<ReduceAlgorithm> algo = std::make_shared<MeanAlgorithm>();
    const NumericRowVisitor visitor(algo);

    // age column: 58, 57, 25
    visitor.visit(*df, 1);
    REQUIRE(algo->result() == (58 + 57 + 25) / 3.0);
}

TEST_CASE("NumericRowVisitor - result() matches underlying algorithm result", "[Visitor]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);  // name
    meta->setColumnType(1, integerColumn);    // age
    meta->setColumnType(2, realColumn);       // value

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "small.csv";
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    const std::shared_ptr<ReduceAlgorithm> algo = std::make_shared<MeanAlgorithm>();
    const NumericRowVisitor visitor(algo);

    // age column: 58, 57, 25
    visitor.visit(*df, 1);
    REQUIRE(visitor.result() == algo->result());
    REQUIRE(visitor.result() == (58 + 57 + 25) / 3.0);
}

TEST_CASE("NumericRowVisitor - several algorithms in one visit", "[Visitor]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);  // name
    meta->setColumnType(1, integerColumn);    // age
    meta->setColumnType(2, realColumn);       // value

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "small.csv";
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();

    const std::shared_ptr<ReduceAlgorithm> minAlgo = std::make_shared<MinAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> maxAlgo = std::make_shared<MaxAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> medianAlgo = std::make_shared<MedianAlgorithm>();
    const NumericRowVisitor visitor({minAlgo, maxAlgo, medianAlgo});

    // value column: 45.2, 11, 431.123
    visitor.visit(*df, 2);
    REQUIRE(visitor.result() == 11);
    REQUIRE(maxAlgo->result() == 431.123);
    REQUIRE(medianAlgo->result() == 45.2);
}

TEST_CASE("NumericRowVisitor - multi-pass median of large 64-bit integers", "[Visitor]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    // more rows than MedianAlgorithm::BUFFER_LIMIT so the median needs extra passes, with every
    // value beyond 2^31 so none fit in a 32-bit int
    constexpr std::int64_t BASE = 5'000'000'000;
    constexpr size64 ROWS = MedianAlgorithm::BUFFER_LIMIT * 2 + 1;
    const std::filesystem::path path = std::filesystem::path("temp") / "numeric_row_visitor_large.csv";
    const ScopedFileCleanup cleanup{path};
    {
        std::ofstream out(path);
        REQUIRE(out);
        out << "id\n";
        for (size64 i = 0; i < ROWS; i++) out << BASE + static_cast<std::int64_t>(i) << "\n";
    }

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    meta->setColumnType(0, integerColumn);

    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);

    DataFramePtr df = dfl.dataFrame();
    REQUIRE(df->rowCount() == ROWS);

    const std::shared_ptr<ReduceAlgorithm> minAlgo = std::make_shared<MinAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> medianAlgo = std::make_shared<MedianAlgorithm>();
    const NumericRowVisitor visitor({minAlgo, medianAlgo});
    visitor.visit(*df, 0);

    REQUIRE(minAlgo->result() == static_cast<double>(BASE));
    REQUIRE(medianAlgo->valid());
    REQUIRE(medianAlgo->result() == static_cast<double>(BASE + static_cast<std::int64_t>(ROWS / 2)));
}
