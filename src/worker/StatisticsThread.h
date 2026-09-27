#ifndef DTP_STATISTICSTHREAD_H
#define DTP_STATISTICSTHREAD_H
#include <optional>
#include <atomic>
#include <QThread>

#include "model/dataframe/DataFrame.h"
#include "model/dataframe/ColumnStatistics.h"
#include "math/VectorAlgorithm.h"

namespace dtp {

/**
 * For a single column
 */
class StatisticsThread : public QThread {
    Q_OBJECT
    std::atomic<bool> _terminateRequested{false};
    DataFramePtr _dataframe;
    size64 _column;
    size32 _id;

   public:
    StatisticsThread(const DataFramePtr& df, size64 column);

    size32 id() const;

    static size32 id(const DataFramePtr& df, size64 column);

    static Id id(const Id& dataframeId, size64 column);

    ~StatisticsThread() override;

    void kill();

   protected:
    void run() override;

   private:
    template <typename StatsT, typename Compute>
    void runWithStats(const char* kind, Compute&& compute);

    void runNumeric();

    void runString();

    void runDate();

    void runCategory(const DataFrameMetadataPtr& meta);

    // nullopt if the cell is not a valid number for the column type
    static std::optional<double> parseNumericCell(ColumnType cellType, std::string_view cell);

    StatisticsThread(const StatisticsThread& other) = delete;
    StatisticsThread(StatisticsThread&& other) noexcept = delete;
    StatisticsThread& operator=(const StatisticsThread& other) = delete;
    StatisticsThread& operator=(StatisticsThread&& other) noexcept = delete;

   signals:
    void complete(const NumericStatisticsPtr& details);

    void complete(const StringStatisticsPtr& details);

    void complete(const CategoryStatisticsPtr& details);

    void complete(const DateStatisticsPtr& details);
};

using StatisticsThreadPtr = std::shared_ptr<StatisticsThread>;

}  // namespace dtp

#endif
