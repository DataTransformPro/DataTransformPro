#include <catch2/catch_test_macros.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"

#include <thread>
#include <chrono>
#include "core/Preference.h"
#include "math/MeanAlgorithm.h"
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
