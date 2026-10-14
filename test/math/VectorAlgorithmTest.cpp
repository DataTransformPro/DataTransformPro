#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers_floating_point.hpp"
#include <filesystem>
#include <thread>
#include <chrono>
#include "core/StrUtil.h"
#include "io/Directory.h"
#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "model/dataframe/DataFrameLoader.h"
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"

using namespace dtp;

/**
* From R Code:

> summary(df$Wound.Healing)
   Min. 1st Qu.  Median    Mean 3rd Qu.    Max.    NA's
-0.4050  0.0200  0.1500  0.1598  0.3025  0.6125      83

*/
TEST_CASE("VectorAlgorithm - mean/median/min/max on a loaded single-column file", "[VectorAlgorithm]") {
    auto prefs = standardPreferences();
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");

    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data";
    path /= "mmc2_singlecol.csv";

    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, prefs, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());

    DataFramePtr df = dfl.dataFrame();
    REQUIRE(df != nullptr);
    REQUIRE(df->rowCount() == 200);
    REQUIRE(df->columnCount() == 1);

    MeanAlgorithm meanAlgorithm;
    MedianAlgorithm medianAlgorithm;
    MinAlgorithm minAlgorithm;
    MaxAlgorithm maxAlgorithm;

    size32 n = df->rowCount();
    for (size32 i = 0; i < n; i++) {
        // every row of small dataframe
        const std::string_view cell = df->at(0, i);  // no rownum
        std::optional<double> val = strutil::parseNumber<double>(cell);
        if (val.has_value()) {
            meanAlgorithm.process(val.value());
            medianAlgorithm.process(val.value());
            minAlgorithm.process(val.value());
            maxAlgorithm.process(val.value());
        }
    }
    meanAlgorithm.calculate();
    double mean = meanAlgorithm.result();
    REQUIRE_THAT(mean, Catch::Matchers::WithinRel(0.1598077, 0.0001));

    medianAlgorithm.calculate();
    double median = medianAlgorithm.result();
    REQUIRE_THAT(median, Catch::Matchers::WithinRel(0.15, 0.001));

    minAlgorithm.calculate();
    double min = minAlgorithm.result();
    REQUIRE_THAT(min, Catch::Matchers::WithinRel(-0.405, 0.001));

    maxAlgorithm.calculate();
    double max = maxAlgorithm.result();
    REQUIRE_THAT(max, Catch::Matchers::WithinRel(0.6125, 0.001));
}
