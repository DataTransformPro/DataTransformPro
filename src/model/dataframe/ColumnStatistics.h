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

struct ColumnStatistics {
    virtual ~ColumnStatistics() = default;

    Id dataframe;
    size32 column = DTP_SIZE32_UNDEFINED;
    std::string columnName;
    size32 n = DTP_SIZE32_UNDEFINED;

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

    static size32 summaryRowCount();

    ColumnType type() const override;
};

using NumericStatisticsPtr = std::shared_ptr<NumericStatistics>;
Q_DECLARE_METATYPE(NumericStatisticsPtr);

struct StringStatistics : ColumnStatistics {
    // 5 visible properties
    size32 shortest = DTP_SIZE32_UNDEFINED;
    size32 longest = DTP_SIZE32_UNDEFINED;
    size32 emptyCount = DTP_SIZE32_UNDEFINED;
    size32 naCount = DTP_SIZE32_UNDEFINED;
    std::vector<CountedItem<std::string>> commonValues;

    StringStatistics() = default;

    // common values is row 6
    size32 summaryRowCount() const;

    ColumnType type() const override;
};

using StringStatisticsPtr = std::shared_ptr<StringStatistics>;
Q_DECLARE_METATYPE(StringStatisticsPtr);

struct CategoryStatistics : ColumnStatistics {
    size16 categories = DTP_SIZE16_UNDEFINED;
    size32 naCount = DTP_SIZE32_UNDEFINED;
    size32 rows = DTP_SIZE32_UNDEFINED;
    std::vector<std::string> labels;
    std::vector<size32> labelCounts;
    std::vector<double> labelPercentages;

    CategoryStatistics() = default;

    // 3 fixed summary rows plus one row per category label
    size32 summaryRowCount() const;

    ColumnType type() const override;
};

using CategoryStatisticsPtr = std::shared_ptr<CategoryStatistics>;
Q_DECLARE_METATYPE(CategoryStatisticsPtr);

struct DateStatistics : ColumnStatistics {
    size32 naCount = DTP_SIZE32_UNDEFINED;
    size32 rows = DTP_SIZE32_UNDEFINED;
    QDateTime oldestDate;
    QDateTime newestDate;

    DateStatistics() = default;

    static size32 summaryRowCount();

    ColumnType type() const override;
};

using DateStatisticsPtr = std::shared_ptr<DateStatistics>;
Q_DECLARE_METATYPE(DateStatisticsPtr);

#endif