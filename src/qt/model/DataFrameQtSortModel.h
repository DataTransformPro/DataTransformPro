#ifndef DTP_DATAFRAMEQTFILTERMODEL_H
#define DTP_DATAFRAMEQTFILTERMODEL_H
#include <qsortfilterproxymodel.h>
#include <string_view>
#include <vector>

namespace dtp {

class DataFrame;

/**
 * sorting and filtering eventually
 */
class DataFrameQtSortModel : public QSortFilterProxyModel {
    Q_OBJECT

    QHash<int, QRegularExpression> _columnFilters;

    // Raw cell per source row of the column being sorted, filled lazily by lessThan() and only
    // held for the duration of sort(). The MemoryMap doesn't index column boundaries, so
    // DataFrame::at() re-parses the row unless it's the thread's most recently accessed one -
    // without this cache every comparison would re-parse two arbitrary rows, i.e. O(n log n)
    // row parses instead of O(n). A null view = not fetched.
    mutable std::vector<std::string_view> _sortKeys;
    mutable int _sortKeyColumn = -1;
    bool _sorting = false;

    std::string_view sortKey(const DataFrame& df, int sourceRow, int sourceColumn) const;

   public:
    explicit DataFrameQtSortModel(QObject* parent = nullptr);

    void setColumnFilters(const QHash<int, QRegularExpression>& filters);

    void clearFilter();

    bool hasFilter() const;

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

    bool lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const override;

   public:
    void sort(int column, Qt::SortOrder order) override;

   public:
    DataFrameQtSortModel(const DataFrameQtSortModel&) = delete;

    DataFrameQtSortModel(DataFrameQtSortModel&&) = delete;

    DataFrameQtSortModel& operator=(const DataFrameQtSortModel&) = delete;

    DataFrameQtSortModel& operator=(DataFrameQtSortModel&&) = delete;
};

}  // namespace dtp

#endif
