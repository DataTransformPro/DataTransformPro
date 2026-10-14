#ifndef DTP_COLSTATS_H
#define DTP_COLSTATS_H
#include <QDateTime>
#include <QMetaType>
#include <vector>

#include "Column.h"
#include "core/Global.h"
#include "core/Id.h"
#include "math/CountedItem.h"
#include "math/KdePoint.h"
#include "math/Math.h"

namespace dtp {

struct ColumnStatistics {
    virtual ~ColumnStatistics() = default;

    Id dataframe;
    size32 column = DTP_SIZE32_UNDEFINED;
    std::string columnName;
    size32 n = DTP_SIZE32_UNDEFINED;

    // number of rows this column contributes to the statistics summary view
    virtual size32 summaryRowCount() const = 0;

    virtual ColumnType type() const = 0;
};

using ColumnStatisticsPtr = std::shared_ptr<ColumnStatistics>;

struct NumericStatistics : ColumnStatistics {
    // 7 visible properties
    double sum = DTP_DOUBLE_UNDEFINED;
    double min = DTP_DOUBLE_UNDEFINED;
    double max = DTP_DOUBLE_UNDEFINED;
    double mean = DTP_DOUBLE_UNDEFINED;
    double median = DTP_DOUBLE_UNDEFINED;
    size32 naCount = DTP_SIZE32_UNDEFINED;
    DensityVectorPtr kde;

    NumericStatistics() = default;

    size32 summaryRowCount() const override;

    ColumnType type() const override;
};

using NumericStatisticsPtr = std::shared_ptr<NumericStatistics>;

struct StringStatistics : ColumnStatistics {
    // 5 visible properties
    size32 shortest = DTP_SIZE32_UNDEFINED;
    size32 longest = DTP_SIZE32_UNDEFINED;
    size32 emptyCount = DTP_SIZE32_UNDEFINED;
    size32 naCount = DTP_SIZE32_UNDEFINED;
    std::vector<CountedItem<std::string>> commonValues;

    StringStatistics() = default;

    // common values is row 6
    size32 summaryRowCount() const override;

    ColumnType type() const override;
};

using StringStatisticsPtr = std::shared_ptr<StringStatistics>;

struct CategoryStatistics : ColumnStatistics {
    size16 categories = DTP_SIZE16_UNDEFINED;
    size32 naCount = DTP_SIZE32_UNDEFINED;
    size32 rows = DTP_SIZE32_UNDEFINED;
    std::vector<std::string> labels;
    std::vector<size32> labelCounts;
    std::vector<double> labelPercentages;

    CategoryStatistics() = default;

    // 3 fixed summary rows plus one row per category label
    size32 summaryRowCount() const override;

    ColumnType type() const override;
};

using CategoryStatisticsPtr = std::shared_ptr<CategoryStatistics>;

struct DateStatistics : ColumnStatistics {
    size32 naCount = DTP_SIZE32_UNDEFINED;
    size32 rows = DTP_SIZE32_UNDEFINED;
    QDateTime oldestDate;
    QDateTime newestDate;

    DateStatistics() = default;

    size32 summaryRowCount() const override;

    ColumnType type() const override;
};

using DateStatisticsPtr = std::shared_ptr<DateStatistics>;

}  // namespace dtp

Q_DECLARE_METATYPE(dtp::NumericStatisticsPtr)
Q_DECLARE_METATYPE(dtp::StringStatisticsPtr)
Q_DECLARE_METATYPE(dtp::CategoryStatisticsPtr)
Q_DECLARE_METATYPE(dtp::DateStatisticsPtr)

#endif
