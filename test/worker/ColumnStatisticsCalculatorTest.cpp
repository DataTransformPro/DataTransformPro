#include <catch2/catch_test_macros.hpp>
#include "helper/LoadHelper.h"
#include "helper/PreferenceHelper.h"
#include "helper/ScopedFileCleanup.h"

#include <cstdint>
#include <fstream>

#include "math/MedianAlgorithm.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameLoader.h"
#include "worker/ColumnStatisticsCalculator.h"

using namespace dtp;

TEST_CASE("ColumnStatisticsCalculator - multi-pass median of large 64-bit integers", "[ColumnStatisticsCalculator]") {
    UserPreferenceListPtr prefList = stripQuotesPref();

    // more rows than MedianAlgorithm::BUFFER_LIMIT so the median needs extra passes, with every
    // value beyond 2^31 so none fit in a 32-bit int
    constexpr std::int64_t BASE = 5'000'000'000;
    constexpr size64 ROWS = MedianAlgorithm::BUFFER_LIMIT * 2 + 1;
    const std::filesystem::path path = std::filesystem::path("temp") / "column_statistics_calculator_large.csv";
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

    const NumericStatisticsPtr stats = calculateNumericStatistics(*df, 0, integerColumn);
    REQUIRE(stats != nullptr);
    REQUIRE(stats->min == static_cast<double>(BASE));
    REQUIRE(stats->median == static_cast<double>(BASE + static_cast<std::int64_t>(ROWS / 2)));
    REQUIRE(stats->naCount == 0);
}
