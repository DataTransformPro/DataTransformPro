#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "core/Preference.h"
#include "helper/LoadHelper.h"
#include "model/dataframe/DataFrameLoader.h"
#include "worker/StatisticsThread.h"

#include "core/ContainerHelper.h"

using namespace dtp;

// name,age,value
static DataFrameMetadataPtr categoryFileMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    meta->setColumnType(0, categoryColumn);
    return meta;
}

// iso,dmy,ambiguous - every column has one NA row
static DataFrameMetadataPtr dateFileMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, dateColumn);
    meta->setColumnType(1, dateColumn);
    meta->setColumnType(2, dateColumn);
    return meta;
}

static DataFramePtr loadTestCsv(const char* name, const DataFrameMetadataPtr& meta, const UserPreferenceListPtr& prefList = stripQuotesPref()) {
    InputConversionPtr input = std::make_shared<InputConversion>();
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / name;
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());

    return dfl.dataFrame();
}

// StatisticsThread only reports results via a Qt signal, and this test binary has no
// running event loop, so the connection must be Direct - it then runs synchronously on
// the worker thread inside run(), and wait() guarantees it has happened before we read
// the captured pointer back out.
TEST_CASE("StatisticsThread numeric column", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("small.csv", smallFileMetadata());

    StatisticsThread thread(df, 1);  // age: 58, 57, 25
    QObject context;
    NumericStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const NumericStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const NumericStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.start();
    thread.wait();

    REQUIRE(result != nullptr);
    REQUIRE(result->n == 3);
    REQUIRE(result->min == 25);
    REQUIRE(result->max == 58);
    REQUIRE(result->sum == 58 + 57 + 25);
    REQUIRE_THAT(result->mean, Catch::Matchers::WithinAbs((58 + 57 + 25) / 3.0, 1e-9));
    REQUIRE(result->median == 57);
    REQUIRE(result->naCount == 0);
}

TEST_CASE("StatisticsThread killed before start reports nothing", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("small.csv", smallFileMetadata());

    StatisticsThread thread(df, 1);
    QObject context;
    NumericStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const NumericStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const NumericStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.kill();
    thread.start();
    thread.wait();

    // the calculation checks for cancellation after the first row, so complete() is never emitted
    REQUIRE(result == nullptr);
}

TEST_CASE("StatisticsThread string column", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("small.csv", smallFileMetadata());

    StatisticsThread thread(df, 0);  // name: serge, kathy, paul
    QObject context;
    StringStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const StringStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const StringStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.start();
    thread.wait();

    REQUIRE(result != nullptr);
    REQUIRE(result->n == 3);
    REQUIRE(result->naCount == 0);
    REQUIRE(result->shortest == static_cast<size32>(std::string_view("\"paul\"").size()));
    REQUIRE(result->longest == static_cast<size32>(std::string_view("\"serge\"").size()));
}

TEST_CASE("StatisticsThread - single category column", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("category_only.csv", categoryFileMetadata());

    StatisticsThread thread(df, 0);  //flavour
    QObject context;
    CategoryStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const CategoryStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const CategoryStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.start();
    thread.wait();
    REQUIRE(result != nullptr);
    REQUIRE(result->n == 9);
    REQUIRE(!result->labels.empty());
    REQUIRE(result->labels.size() == 3);
    REQUIRE(vectorContains<std::string>(result->labels, "strawberry"));
    REQUIRE(vectorContains<std::string>(result->labels, "vanilla"));
    REQUIRE(vectorContains<std::string>(result->labels, "chocolate"));
    REQUIRE(result->naCount == 0);
}

TEST_CASE("StatisticsThread - category column with NA cells", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("category_na.csv", categoryFileMetadata());

    StatisticsThread thread(df, 0);  // strawberry, NA, vanilla, strawberry, NA
    QObject context;
    CategoryStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const CategoryStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const CategoryStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.start();
    thread.wait();
    REQUIRE(result != nullptr);
    REQUIRE(result->n == 5);
    REQUIRE(result->naCount == 2);
    // NA is counted, not reported as a category label
    REQUIRE(result->labels.size() == 2);
    REQUIRE(vectorContains<std::string>(result->labels, "strawberry"));
    REQUIRE(vectorContains<std::string>(result->labels, "vanilla"));
    REQUIRE(!vectorContains<std::string>(result->labels, "NA"));
}

static DateStatisticsPtr runDateStatistics(const DataFramePtr& df, size64 column) {
    StatisticsThread thread(df, column);
    QObject context;
    DateStatisticsPtr result;
    QObject::connect(
        &thread, QOverload<const DateStatisticsPtr&>::of(&StatisticsThread::complete), &context,
        [&result](const DateStatisticsPtr& stats) { result = stats; }, Qt::DirectConnection);

    thread.start();
    thread.wait();
    return result;
}

static QDateTime date(int year, int month, int day) {
    return QDateTime(QDate(year, month, day), QTime(0, 0));
}

TEST_CASE("StatisticsThread date column - ISO format", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("dates.csv", dateFileMetadata());

    const DateStatisticsPtr result = runDateStatistics(df, 0);  // 2021-06-15, 2019-01-03, NA, 2020-12-25
    REQUIRE(result != nullptr);
    REQUIRE(result->n == 4);
    REQUIRE(result->naCount == 1);
    REQUIRE(result->oldestDate == date(2019, 1, 3));
    REQUIRE(result->newestDate == date(2021, 6, 15));
}

TEST_CASE("StatisticsThread date column - detected non-ISO format", "[StatisticsThread]") {
    DataFramePtr df = loadTestCsv("dates.csv", dateFileMetadata());

    const DateStatisticsPtr result = runDateStatistics(df, 1);  // 25-12-2020, 03-01-2019, NA, 15-06-2021
    REQUIRE(result != nullptr);
    REQUIRE(result->n == 4);
    REQUIRE(result->naCount == 1);
    REQUIRE(result->oldestDate == date(2019, 1, 3));
    REQUIRE(result->newestDate == date(2021, 6, 15));
}

TEST_CASE("StatisticsThread date column - preferred format resolves ambiguous dates", "[StatisticsThread]") {
    // 03/04/2020, 01/02/2021, NA, 05/01/2020
    SECTION("day first") {
        DataFramePtr df = loadTestCsv("dates.csv", dateFileMetadata(), dateFormatPref("dd/MM/yyyy"));
        const DateStatisticsPtr result = runDateStatistics(df, 2);
        REQUIRE(result != nullptr);
        REQUIRE(result->naCount == 1);
        REQUIRE(result->oldestDate == date(2020, 1, 5));
        REQUIRE(result->newestDate == date(2021, 2, 1));
    }
    SECTION("month first") {
        DataFramePtr df = loadTestCsv("dates.csv", dateFileMetadata(), dateFormatPref("MM/dd/yyyy"));
        const DateStatisticsPtr result = runDateStatistics(df, 2);
        REQUIRE(result != nullptr);
        REQUIRE(result->naCount == 1);
        REQUIRE(result->oldestDate == date(2020, 3, 4));
        REQUIRE(result->newestDate == date(2021, 1, 2));
    }
}
