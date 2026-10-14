#include <algorithm>
#include <cmath>
#include <limits>
#include <list>
#include <random>
#include <vector>
#include <catch2/catch_test_macros.hpp>

#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/SumAlgorithm.h"

using namespace dtp;

// edge cases
TEST_CASE("Max - single zero", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Max - implicit numeric conversions", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.process(1);
    algo.process(static_cast<size16>(5));
    algo.process(static_cast<int>(3));
    algo.process(static_cast<size32>(9));
    algo.process(static_cast<long long>(2));
    algo.process(4.0f);
    algo.process(7.0);

    REQUIRE(algo.result() == 9);
}

TEST_CASE("Max - processNA is a no-op", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.processNA();
    algo.process(3);
    algo.processNA();
    algo.process(7);

    REQUIRE(algo.result() == 7);
}

TEST_CASE("Max - valid", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(-5);
    REQUIRE(algo.valid());
}

TEST_CASE("Max - calculate is a no-op", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    algo.process(5);
    algo.calculate();

    REQUIRE(algo.result() == 5);
}

// max's "no data yet" sentinel is -Infinity - a column that legitimately contains only
// -Infinity must not be misreported as invalid just because the result equals that sentinel
TEST_CASE("Max - valid when the only value processed is -Infinity", "[MaxAlgorithm]") {
    MaxAlgorithm algo;
    algo.process(-std::numeric_limits<double>::infinity());

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == -std::numeric_limits<double>::infinity());
}

TEST_CASE("Min - single zero", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Min - implicit numeric conversions", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.process(static_cast<short>(5));
    algo.process(static_cast<size16>(1));
    algo.process(static_cast<int>(9));
    algo.process(static_cast<size32>(3));
    algo.process(static_cast<long long>(7));
    algo.process(2.0f);
    algo.process(4.0);

    REQUIRE(algo.result() == 1);
}

TEST_CASE("Min - processNA is a no-op", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.processNA();
    algo.process(9);
    algo.processNA();
    algo.process(3);

    REQUIRE(algo.result() == 3);
}

TEST_CASE("Min - valid", "[MinAlgorithm]") {
    MinAlgorithm algo;
    REQUIRE_FALSE(algo.valid());

    algo.process(5);
    REQUIRE(algo.valid());
}

TEST_CASE("Min - calculate is a no-op", "[MinAlgorithm]") {
    MinAlgorithm algo;
    algo.process(5);
    algo.calculate();

    REQUIRE(algo.result() == 5);
}

// min's "no data yet" sentinel is DTP_DOUBLE_MAX - a column that legitimately contains that
// exact value must not be misreported as invalid just because the result equals the sentinel
TEST_CASE("Min - valid when the only value processed equals the sentinel DTP_DOUBLE_MAX", "[MinAlgorithm]") {
    MinAlgorithm algo;
    algo.process(std::numeric_limits<double>::max());

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::max());
}

// the "no data yet" starting value is +infinity - a column of only +inf must still be valid
TEST_CASE("Min - valid when the only value processed is +infinity", "[MinAlgorithm]") {
    MinAlgorithm algo;
    algo.process(std::numeric_limits<double>::infinity());

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::infinity());
}

TEST_CASE("Min - skips NaN", "[MinAlgorithm]") {
    MinAlgorithm algo;

    algo.process(std::numeric_limits<double>::quiet_NaN());
    REQUIRE_FALSE(algo.valid());

    algo.process(4);
    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.process(2);
    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 2);
}

TEST_CASE("Max - skips NaN", "[MaxAlgorithm]") {
    MaxAlgorithm algo;

    algo.process(std::numeric_limits<double>::quiet_NaN());
    REQUIRE_FALSE(algo.valid());

    algo.process(2);
    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.process(4);
    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 4);
}

TEST_CASE("Sum - single zero", "[SumAlgorithm]") {
    SumAlgorithm algo;

    algo.process(0);
    REQUIRE(0 == algo.result());
}

TEST_CASE("Sum - skips NaN", "[SumAlgorithm]") {
    SumAlgorithm algo;

    algo.process(std::numeric_limits<double>::quiet_NaN());
    REQUIRE_FALSE(algo.valid());

    algo.process(1.5);
    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.process(2.5);
    REQUIRE(algo.valid());
    REQUIRE(4.0 == algo.result());
}

TEST_CASE("Mean - single zero", "[MeanAlgorithm]") {
    MeanAlgorithm algo;

    algo.process(0);
    algo.calculate();
    REQUIRE(0 == algo.result());
}

// a column whose mean legitimately computes to +Infinity must not be misreported as invalid
TEST_CASE("Mean - valid when the computed mean is +Infinity", "[MeanAlgorithm]") {
    MeanAlgorithm algo;
    algo.process(std::numeric_limits<double>::infinity());
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::infinity());
}

TEST_CASE("Mean - skips NaN", "[MeanAlgorithm]") {
    MeanAlgorithm algo;

    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.calculate();
    REQUIRE_FALSE(algo.valid());

    algo.process(1.0);
    algo.process(std::numeric_limits<double>::quiet_NaN());
    algo.process(3.0);
    algo.calculate();
    REQUIRE(algo.valid());
    REQUIRE(2.0 == algo.result());
}

TEST_CASE("Median - single zero", "[MedianAlgorithm]") {
    MedianAlgorithm algo;

    algo.process(0);
    algo.calculate();
    REQUIRE(0 == algo.result());
}

// a column whose median legitimately is +Infinity must not be misreported as invalid
TEST_CASE("Median - valid when the computed median is +Infinity", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    algo.process(std::numeric_limits<double>::infinity());
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == std::numeric_limits<double>::infinity());
}

TEST_CASE("Median - odd count, unsorted", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {9.0, 1.0, 7.0, 3.0, 5.0}) algo.process(v);
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 5.0);
}

TEST_CASE("Median - even count, unsorted, averages the two middle values", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {8.0, 2.0, 6.0, 4.0}) algo.process(v);
    algo.calculate();

    REQUIRE(algo.valid());
    REQUIRE(algo.result() == 5.0);
}

TEST_CASE("Median - duplicate values", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (double v : {3.0, 3.0, 1.0, 3.0, 9.0}) algo.process(v);
    algo.calculate();
    REQUIRE(algo.result() == 3.0);

    MedianAlgorithm even;
    for (double v : {2.0, 2.0, 2.0, 2.0}) even.process(v);
    even.calculate();
    REQUIRE(even.result() == 2.0);
}

// drives MedianAlgorithm the way StatisticsThread does - feeds the values again while it asks for
// another pass. Returns the number of passes made
static size32 radixMedian(MedianAlgorithm& algo, const std::vector<double>& values) {
    size32 passes = 1;
    for (double v : values) algo.process(v);
    while (algo.nextPass()) {
        passes++;
        for (double v : values) algo.process(v);
    }
    algo.calculate();
    return passes;
}

static double sortedMedian(std::vector<double> values) {
    std::ranges::sort(values);
    const size64 n = values.size();
    return n % 2 ? values[n / 2] : (values[n / 2 - 1] + values[n / 2]) / 2.0;
}

TEST_CASE("Median - radix select matches a full sort, odd and even counts", "[MedianAlgorithm]") {
    std::mt19937_64 rng(42);
    std::normal_distribution<double> dist(-3.5, 1000.0);
    for (size64 n : {MedianAlgorithm::BUFFER_LIMIT + 1, size64{250'000}, size64{250'001}}) {
        std::vector<double> values(n);
        for (double& v : values) v = dist(rng);

        MedianAlgorithm algo;
        const size32 passes = radixMedian(algo, values);
        REQUIRE(passes > 1);
        REQUIRE(algo.valid());
        REQUIRE(algo.result() == sortedMedian(values));
    }
}

TEST_CASE("Median - at the buffer limit stays single pass", "[MedianAlgorithm]") {
    std::vector<double> values(MedianAlgorithm::BUFFER_LIMIT);
    for (size64 i = 0; i < values.size(); i++) values[i] = static_cast<double>((i * 7919) % values.size());

    MedianAlgorithm algo;
    REQUIRE(radixMedian(algo, values) == 1);
    REQUIRE(algo.result() == sortedMedian(values));
}

TEST_CASE("Median - radix select, shuffled integers", "[MedianAlgorithm]") {
    std::vector<double> values(300'000);
    for (size64 i = 0; i < values.size(); i++) values[i] = static_cast<double>(i);
    std::ranges::shuffle(values, std::mt19937_64(7));

    MedianAlgorithm algo;
    radixMedian(algo, values);
    REQUIRE(algo.result() == 149'999.5);
}

TEST_CASE("Median - radix select, all values identical", "[MedianAlgorithm]") {
    const std::vector<double> values(200'000, 4.25);

    MedianAlgorithm algo;
    REQUIRE(radixMedian(algo, values) == 1);  // range min == max ends it after the first pass
    REQUIRE(algo.result() == 4.25);
}

TEST_CASE("Median - radix select, heavy duplicates at the median", "[MedianAlgorithm]") {
    std::mt19937_64 rng(3);
    std::uniform_real_distribution<double> dist(1.0, 1e6);
    std::vector<double> values(200'000, 0.0);
    for (size32 i = 0; i < 60'000; i++) {
        values.push_back(dist(rng));
        values.push_back(-dist(rng));
    }

    MedianAlgorithm algo;
    radixMedian(algo, values);
    REQUIRE(algo.result() == 0.0);
}

// even count where the two middle values land in different buckets - the lower median comes from
// the largest value below the selected range
TEST_CASE("Median - radix select, lower median below the selected bucket", "[MedianAlgorithm]") {
    std::vector<double> values(150'000, -1.0);
    values.insert(values.end(), 150'000, 1.0);
    std::ranges::shuffle(values, std::mt19937_64(11));

    MedianAlgorithm algo;
    radixMedian(algo, values);
    REQUIRE(algo.result() == 0.0);
}

TEST_CASE("Median - radix select skips NaN and handles infinities", "[MedianAlgorithm]") {
    std::mt19937_64 rng(5);
    std::uniform_real_distribution<double> dist(-1e3, 1e3);
    std::vector<double> values(150'001);
    for (double& v : values) v = dist(rng);
    values[10] = std::numeric_limits<double>::infinity();
    values[20] = -std::numeric_limits<double>::infinity();
    const double expected = sortedMedian(values);

    values.push_back(std::numeric_limits<double>::quiet_NaN());
    values.push_back(std::numeric_limits<double>::quiet_NaN());

    MedianAlgorithm algo;
    radixMedian(algo, values);
    REQUIRE(algo.result() == expected);
}

TEST_CASE("Median - over the buffer limit without extra passes is invalid", "[MedianAlgorithm]") {
    MedianAlgorithm algo;
    for (size64 i = 0; i <= MedianAlgorithm::BUFFER_LIMIT; i++) algo.process(static_cast<double>(i));
    algo.calculate();

    REQUIRE_FALSE(algo.valid());
    REQUIRE(isUndefined(algo.result()));
}
