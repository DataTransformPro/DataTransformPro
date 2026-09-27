#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <functional>
#include <thread>
#include <vector>
#include <QCoreApplication>

#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "helper/SubscriptionGuard.h"
#include "core/ISubscriber.h"
#include "core/PubSub.h"
#include "core/Preference.h"
#include "qt/DataframeStatsCache.h"
#include "qt/KernelDataMessage.h"
#include "qt/NumericStatisticsMessage.h"
#include "qt/StringStatisticsMessage.h"

using namespace dtp;

namespace {

// captures the messages DataframeStatsCache publishes, so tests can observe cache
// hit/miss behaviour without reaching into its private state
class StatsCaptureSubscriber : public ISubscriber {
   public:
    size32 numericCount = 0;
    size32 stringCount = 0;
    size32 kdeCount = 0;
    NumericStatisticsPtr lastNumeric;
    StringStatisticsPtr lastString;

    void handleMessage(Message* msg) override {
        switch (msg->id()) {
            case NumericStatisticsMessage::typeID: {
                auto* m = dynamic_cast<NumericStatisticsMessage*>(msg);
                if (m == nullptr) return;
                lastNumeric = m->statistics();
                numericCount++;
                break;
            }
            case StringStatisticsMessage::typeID: {
                auto* m = dynamic_cast<StringStatisticsMessage*>(msg);
                if (m == nullptr) return;
                lastString = m->statistics();
                stringCount++;
                break;
            }
            case KernelDataMessage::typeID:
                kdeCount++;
                break;
            default:
                break;
        }
    }
};

// pumps the event loop until the worker thread's queued signal has been delivered, or
// the timeout expires - DataframeStatsCache delivers a cache miss asynchronously via a
// cross-thread signal, so the receiving (main/test) thread needs a running event loop.
void waitFor(const std::function<bool()>& done, int maxWaitMs = 5000) {
    int waited = 0;
    while (!done() && waited < maxWaitMs) {
        QCoreApplication::processEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        waited += 10;
    }
}

}  // namespace

TEST_CASE("DataframeStatsCache numeric column - cache miss then cache hit", "[DataframeStatsCache]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFramePtr df = loadSmallCsv();

    std::shared_ptr<PubSub> ps = PubSub::instance();
    StatsCaptureSubscriber subscriber;
    SubscriptionGuard guard(ps, {NumericStatisticsMessage::typeID, KernelDataMessage::typeID}, &subscriber);

    DataframeStatsCache cache;

    // age: 58, 57, 25 - cache miss, spawns a worker thread
    cache.getStatistics(df, 1);
    waitFor([&] { return subscriber.numericCount > 0; });

    REQUIRE(subscriber.numericCount == 1);
    REQUIRE(subscriber.kdeCount == 1);
    REQUIRE(subscriber.lastNumeric != nullptr);
    REQUIRE(subscriber.lastNumeric->n == 3);
    REQUIRE(subscriber.lastNumeric->min == 25);
    REQUIRE(subscriber.lastNumeric->max == 58);
    REQUIRE(subscriber.lastNumeric->sum == 58 + 57 + 25);

    // second request for the same column must be served from the cache synchronously -
    // no further waiting/event pumping should be needed for the message to arrive
    cache.getStatistics(df, 1);

    REQUIRE(subscriber.numericCount == 2);
    REQUIRE(subscriber.kdeCount == 2);
}

TEST_CASE("DataframeStatsCache string column - cache miss then cache hit", "[DataframeStatsCache]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFramePtr df = loadSmallCsv();

    std::shared_ptr<PubSub> ps = PubSub::instance();
    StatsCaptureSubscriber subscriber;
    SubscriptionGuard guard(ps, {StringStatisticsMessage::typeID}, &subscriber);

    DataframeStatsCache cache;

    // name: "serge", "kathy", "paul" - cache miss, spawns a worker thread
    cache.getStatistics(df, 0);
    waitFor([&] { return subscriber.stringCount > 0; });

    REQUIRE(subscriber.stringCount == 1);
    REQUIRE(subscriber.lastString != nullptr);
    REQUIRE(subscriber.lastString->n == 3);
    REQUIRE(subscriber.lastString->naCount == 0);
    REQUIRE(subscriber.lastString->shortest == static_cast<size32>(std::string_view("\"paul\"").size()));
    REQUIRE(subscriber.lastString->longest == static_cast<size32>(std::string_view("\"serge\"").size()));

    // second request for the same column must be served from the cache synchronously
    cache.getStatistics(df, 0);

    REQUIRE(subscriber.stringCount == 2);
}

TEST_CASE("DataframeStatsCache destructor stops in-flight worker threads safely", "[DataframeStatsCache]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFramePtr df = loadSmallCsv();

    {
        DataframeStatsCache cache;
        cache.getStatistics(df, 1);
        // cache is destroyed here - its dtor must kill()/wait() any still-running
        // worker thread rather than crash or hang
    }

    // reaching here at all (no crash, no hang) is what this test is checking -
    // the destructor has no other observable state to assert on
    SUCCEED("cache destructor returned without hanging or crashing on an in-flight worker thread");
}
