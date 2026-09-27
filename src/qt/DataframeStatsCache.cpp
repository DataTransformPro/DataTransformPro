#include "DataframeStatsCache.h"

#include "NumericStatisticsMessage.h"
#include "StringStatisticsMessage.h"
#include "core/PubSub.h"
#include <spdlog/sinks/basic_file_sink.h>

#include "CategoryStatisticsMessage.h"
#include "DateStatisticsMessage.h"
#include "KernelDataMessage.h"
#include "io/Directory.h"

namespace dtp {

static const auto logger = spdlog::basic_logger_mt("DataframeStatsCache", LOG_FILE());

DataframeStatsCache::DataframeStatsCache() {
    // register once; queued cross-thread delivery needs these metatypes known to Qt
    // call qRegisterMetaType<T>() before the first queued signal-slot connection is established
    qRegisterMetaType<NumericStatisticsPtr>("NumericStatisticsPtr");
    qRegisterMetaType<StringStatisticsPtr>("StringStatisticsPtr");
    qRegisterMetaType<CategoryStatisticsPtr>("CategoryStatisticsPtr");
    qRegisterMetaType<DateStatisticsPtr>("DateStatisticsPtr");
}

DataframeStatsCache::~DataframeStatsCache() {
    _cachedStats.clear();

    // stop threads
    logger->info("Stopping all running stats threads before shutdown");
    for (const auto& value : _runningThreads | std::views::values) {
        value->kill();
        value->wait();
    }
    logger->info("All running stats threads shutdown successfully");

    _runningThreads.clear();
}

// column types StatisticsThread emits statistics for; boolean/mixed/unknown produce none
static bool hasStatisticsFor(ColumnType type) {
    switch (type) {
        case integerColumn:
        case realColumn:
        case characterColumn:
        case categoryColumn:
        case dateColumn:
            return true;
        default:
            return false;
    }
}

template <typename MessageT, typename StatsPtr>
static void publishStatistics(const StatsPtr& stats) {
    MessageT msg(stats->dataframe, stats->column, stats);
    PubSub::instance()->publish(msg);
}

void DataframeStatsCache::getStatistics(const DataFramePtr& df, size32 column) {
    const Id id = StatisticsThread::id(df->id(), column);
    if (hasCompleted(id) && hasStatistics(id)) {
        ColumnStatisticsPtr stats = _cachedStats[id];
        logger->debug("Stats cache hit for dataframe: {} col: {}", df->name(), column);
        logger->info("Stats found in cache for {}", df->id());
        switch (stats->type()) {
            case numericColumn: {
                NumericStatisticsPtr s = std::static_pointer_cast<NumericStatistics>(stats);
                publishStatistics<NumericStatisticsMessage>(s);

                // update kernel density plot
                KernelDataMessage kdm(df->id(), column, s->columnName, s->kde);
                PubSub::instance()->publish(kdm);
                break;
            }
            case characterColumn: {
                StringStatisticsPtr s = std::static_pointer_cast<StringStatistics>(stats);
                publishStatistics<StringStatisticsMessage>(s);
                break;
            }
            case categoryColumn: {
                CategoryStatisticsPtr s = std::static_pointer_cast<CategoryStatistics>(stats);
                publishStatistics<CategoryStatisticsMessage>(s);
                break;
            }
            case dateColumn: {
                DateStatisticsPtr s = std::static_pointer_cast<DateStatistics>(stats);
                publishStatistics<DateStatisticsMessage>(s);
                break;
            }
            default:
                logger->warn("Unsupported statistics type asked for");
        }
        return;
    }
    if (_runningThreads.contains(id)) {
        logger->debug("Stats thread already running for dataframe: {} col: {}", df->name(), column);
        return;
    }

    // once the column types are known, don't spawn a thread that can only end without stats.
    // If metadata isn't ready yet the thread waits for it, and is reaped via finished() if it ends empty.
    const DataFrameMetadataPtr meta = df->metadata();
    if (meta != nullptr && meta->isReady() && !hasStatisticsFor(meta->columnType(column))) {
        logger->debug("No statistics for type of dataframe: {} col: {}", df->name(), column);
        return;
    }
    logger->debug("Stats cache MISS for dataframe: {} col: {}", df->name(), column);
    // spawn a thread
    StatisticsThreadPtr thread = std::make_shared<StatisticsThread>(df, column);

    connect(thread.get(), static_cast<void (StatisticsThread::*)(const NumericStatisticsPtr&)>(&StatisticsThread::complete), this,
            &DataframeStatsCache::processNewNumericStatistics);
    connect(thread.get(), static_cast<void (StatisticsThread::*)(const StringStatisticsPtr&)>(&StatisticsThread::complete), this,
            &DataframeStatsCache::processNewStringStatistics);
    connect(thread.get(), static_cast<void (StatisticsThread::*)(const CategoryStatisticsPtr&)>(&StatisticsThread::complete), this,
            &DataframeStatsCache::processNewCategoryStatistics);
    connect(thread.get(), static_cast<void (StatisticsThread::*)(const DateStatisticsPtr&)>(&StatisticsThread::complete), this,
            &DataframeStatsCache::processNewDateStatistics);

    // a thread can end without emitting complete() (no stats for the type, cancellation, exception),
    // so also reap it on finished(); otherwise it stays in _runningThreads forever. Queued to the
    // UI thread, so by the time it runs the worker is finished and ~StatisticsThread doesn't block.
    // Compare the pointer so a finished event can never erase a newer thread with the same id.
    connect(thread.get(), &QThread::finished, this, [this, id, raw = thread.get()]() {
        const auto it = _runningThreads.find(id);
        if (it != _runningThreads.end() && it->second.get() == raw) {
            logger->debug("Stats thread {} finished - removing from running threads", id);
            _runningThreads.erase(it);
        }
    });

    // _runningThreads holds the only owning reference: erasing it (in processNew*Statistics or on
    // finished) runs ~StatisticsThread, which blocks the UI thread in wait() if the worker is still running.

    // save before start() so the thread can never finish before it is tracked.
    _runningThreads.emplace(id, thread);
    thread->start();
}

bool DataframeStatsCache::hasCompleted(const Id& threadId) const {
    return !(_runningThreads.contains(threadId));
}

bool DataframeStatsCache::hasStatistics(const Id& threadId) const {
    return _cachedStats.contains(threadId);
}

/**
 * After completion, add stats to cache and terminate the thread nicely
 * @param stats
 */
void DataframeStatsCache::cacheStatistics(const ColumnStatisticsPtr& stats) {
    const Id id = StatisticsThread::id(stats->dataframe, stats->column);
    logger->info("Basic Statistics for {} complete. Adding to cache.", stats->dataframe);
    // add to cached stats
    _cachedStats[id] = stats;

    // remove running thread
    logger->info("Stopping stats thread {}", id);
    const std::map<Id, StatisticsThreadPtr>::iterator it = _runningThreads.find(id);
    if (it == _runningThreads.end()) return;

    // need to terminate thread specifically
    it->second->quit();
    it->second->wait(2000);
    _runningThreads.erase(it);
}

// only called when thread completes
void DataframeStatsCache::processNewNumericStatistics(const NumericStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishStatistics<NumericStatisticsMessage>(stats);

    KernelDataMessage kde(stats->dataframe, stats->column, stats->columnName, stats->kde);
    PubSub::instance()->publish(kde);
}

// only called when thread completes
void DataframeStatsCache::processNewStringStatistics(const StringStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishStatistics<StringStatisticsMessage>(stats);
}

// only called when thread completes
void DataframeStatsCache::processNewCategoryStatistics(const CategoryStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishStatistics<CategoryStatisticsMessage>(stats);
}

void DataframeStatsCache::processNewDateStatistics(const DateStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishStatistics<DateStatisticsMessage>(stats);
}

}  // namespace dtp
