#ifndef DTP_STATISTICSTHREAD_H
#define DTP_STATISTICSTHREAD_H
#include <atomic>
#include <QThread>

#include "model/dataframe/DataFrame.h"
#include "model/dataframe/ColumnStatistics.h"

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
    template <typename Signal, typename Calculate>
    void runWithStats(const char* kind, Signal signal, Calculate&& calculate);

    void runNumeric(ColumnType type);

    void runString();

    void runDate();

    void runCategory();

    StatisticsThread(const StatisticsThread& other) = delete;
    StatisticsThread(StatisticsThread&& other) = delete;
    StatisticsThread& operator=(const StatisticsThread& other) = delete;
    StatisticsThread& operator=(StatisticsThread&& other) = delete;

   signals:
    void numericComplete(const NumericStatisticsPtr& details);

    void stringComplete(const StringStatisticsPtr& details);

    void categoryComplete(const CategoryStatisticsPtr& details);

    void dateComplete(const DateStatisticsPtr& details);
};

using StatisticsThreadPtr = std::shared_ptr<StatisticsThread>;

}  // namespace dtp

#endif
