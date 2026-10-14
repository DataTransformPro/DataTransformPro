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

// publishes stats (and, for numeric columns, the KDE curve) to subscribers; shared by the cache-hit
// path and the processNew*Statistics slots so both always publish the same messages
static void publishCached(const ColumnStatisticsPtr& stats) {
    switch (stats->type()) {
        case numericColumn: {
            const NumericStatisticsPtr s = std::static_pointer_cast<NumericStatistics>(stats);
            publishStatistics<NumericStatisticsMessage>(s);

            // update kernel density plot
            KernelDataMessage kdm(s->dataframe, s->column, s->columnName, s->kde);
            PubSub::instance()->publish(kdm);
            break;
        }
        case characterColumn:
            publishStatistics<StringStatisticsMessage>(std::static_pointer_cast<StringStatistics>(stats));
            break;
        case categoryColumn:
            publishStatistics<CategoryStatisticsMessage>(std::static_pointer_cast<CategoryStatistics>(stats));
            break;
        case dateColumn:
            publishStatistics<DateStatisticsMessage>(std::static_pointer_cast<DateStatistics>(stats));
            break;
        default:
            logger->warn("Unsupported statistics type asked for");
    }
}

void DataframeStatsCache::requestStatistics(const DataFramePtr& df, size32 column) {
    const Id id = StatisticsThread::id(df->id(), column);
    if (hasCompleted(id) && hasStatistics(id)) {
        logger->debug("Stats cache hit for dataframe: {} col: {}", df->name(), column);
        logger->info("Stats found in cache for {}", df->id());
        publishCached(_cachedStats[id]);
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

    connect(thread.get(), &StatisticsThread::numericComplete, this,
            &DataframeStatsCache::processNewNumericStatistics);
    connect(thread.get(), &StatisticsThread::stringComplete, this,
            &DataframeStatsCache::processNewStringStatistics);
    connect(thread.get(), &StatisticsThread::categoryComplete, this,
            &DataframeStatsCache::processNewCategoryStatistics);
    connect(thread.get(), &StatisticsThread::dateComplete, this,
            &DataframeStatsCache::processNewDateStatistics);

    // a thread can end without emitting a *Complete signal (no stats for the type, cancellation, exception),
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

// drops cached stats for a closed dataframe; otherwise they live until shutdown
void DataframeStatsCache::evict(const Id& dataframeId) {
    const auto erased = std::erase_if(_cachedStats, [&dataframeId](const auto& entry) { return entry.second->dataframe == dataframeId; });
    logger->debug("Evicted {} cached stats for dataframe {}", erased, dataframeId);
}

/**
 * After completion, add stats to cache and release the finished thread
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

    // the *Complete signals are emitted at the end of run(), so the wait in ~StatisticsThread is brief
    _runningThreads.erase(it);
}

// only called when thread completes
void DataframeStatsCache::processNewNumericStatistics(const NumericStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishCached(stats);
}

// only called when thread completes
void DataframeStatsCache::processNewStringStatistics(const StringStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishCached(stats);
}

// only called when thread completes
void DataframeStatsCache::processNewCategoryStatistics(const CategoryStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishCached(stats);
}

void DataframeStatsCache::processNewDateStatistics(const DateStatisticsPtr& stats) {
    cacheStatistics(stats);
    publishCached(stats);
}

}  // namespace dtp
