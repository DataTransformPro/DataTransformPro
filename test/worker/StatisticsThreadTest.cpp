#include <QtCore/qthread.h>
#include <catch2/catch_test_macros.hpp>

#include <thread>
#include <chrono>
#include "core/Preference.h"
#include "model/dataframe/DataFrameLoader.h"
#include "worker/StatisticsThread.h"

#include "core/ContainerHelper.h"

using namespace dtp;

static UserPreferenceListPtr stripQuotesPref() {
    UserPreferenceListPtr prefList = std::make_shared<UserPreferenceList>();

    UserPreferencePtr pref =
        std::make_shared<UserPreference>(PREF_FIELD_STRIP_QUOTES, PREF_CAT_DATA_PROCESS, "strip quotes from data", UserPreferenceType::Boolean);
    pref->setValue(true);
    prefList->addPreference(pref);

    UserPreferencePtr pref2 = std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "field delimiter", UserPreferenceType::Factor);
    pref2->setValue(",");
    prefList->addPreference(pref2);
    return prefList;
}

// name,age,value
static DataFrameMetadataPtr smallFileMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, characterColumn);
    meta->setColumnType(1, integerColumn);
    meta->setColumnType(2, realColumn);
    return meta;
}
// name,age,value
static DataFrameMetadataPtr categoryFileMetadata() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    meta->setColumnType(0, categoryColumn);
   // HERE meta->setColumnCategory(0, "name");
    return meta;
}

static DataFramePtr loadTestCsv(const char* name, const DataFrameMetadataPtr& meta) {
    UserPreferenceListPtr prefList = stripQuotesPref();
    InputConversionPtr input = std::make_shared<InputConversion>();
    std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / name;
    DataFrameLoader dfl(path, meta, prefList, input);
    dfl.spawn(NO_ID);

    while (!dfl.hasCompleted()) std::this_thread::sleep_for(std::chrono::milliseconds(10));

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
    REQUIRE(result->naCount == 0);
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
