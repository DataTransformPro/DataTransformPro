#ifndef DTP_DATAFRAMESTATSCACHE_H
#define DTP_DATAFRAMESTATSCACHE_H
#include "math/KdePoint.h"

#include <map>

#include "worker/StatisticsThread.h"

namespace dtp {

// manages all threads for caller
// owns all stats objects
class DataframeStatsCache : public QObject {
    Q_OBJECT;

    std::map<Id, StatisticsThreadPtr> _runningThreads;  // erased when the thread completes or is stopped
    std::map<Id, ColumnStatisticsPtr> _cachedStats;

   public:
    DataframeStatsCache();

    ~DataframeStatsCache() override;

    // publishes cached statistics for the column, or starts a worker that publishes them on completion
    void requestStatistics(const DataFramePtr& df, size32 column);

    void evict(const Id& dataframeId);

    DataframeStatsCache(const DataframeStatsCache&) = delete;

    DataframeStatsCache(DataframeStatsCache&&) = delete;

    DataframeStatsCache& operator=(const DataframeStatsCache&) = delete;

    DataframeStatsCache& operator=(DataframeStatsCache&&) = delete;

   public slots:
    void processNewNumericStatistics(const NumericStatisticsPtr& stats);

    void processNewStringStatistics(const StringStatisticsPtr& stats);

    void processNewCategoryStatistics(const CategoryStatisticsPtr& stats);

    void processNewDateStatistics(const DateStatisticsPtr& stats);

   private:
    bool hasCompleted(const Id& threadId) const;

    bool hasStatistics(const Id& threadId) const;

    void cacheStatistics(const ColumnStatisticsPtr& stats);
};

using DataframeStatsCachePtr = std::shared_ptr<DataframeStatsCache>;

}  // namespace dtp

#endif
