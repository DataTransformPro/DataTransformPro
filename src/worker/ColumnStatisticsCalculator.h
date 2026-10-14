#ifndef DTP_COLUMNSTATISTICSCALCULATOR_H
#define DTP_COLUMNSTATISTICSCALCULATOR_H

#include <atomic>

#include "model/dataframe/ColumnStatistics.h"
#include "model/dataframe/DataFrame.h"

namespace dtp {

/**
 * Per-column statistics shared by StatisticsThread (one column, in the background) and
 * ReportGenerator (every column, for a report). Each function scans the whole column on the
 * calling thread and returns fully filled statistics, or nullptr if cancelRequested became true
 * part way through. A null cancelRequested means the scan can't be cancelled.
 */

// type must be integerColumn or realColumn - it picks how cells are parsed
NumericStatisticsPtr calculateNumericStatistics(const DataFrame& df, size64 column, ColumnType type,
                                                const std::atomic<bool>* cancelRequested = nullptr);

StringStatisticsPtr calculateStringStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested = nullptr);

DateStatisticsPtr calculateDateStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested = nullptr);

CategoryStatisticsPtr calculateCategoryStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested = nullptr);

}  // namespace dtp

#endif
