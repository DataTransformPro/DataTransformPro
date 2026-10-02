#ifndef DTP_DATAFRAMEQTFILTERMODEL_H
#define DTP_DATAFRAMEQTFILTERMODEL_H
#include <qsortfilterproxymodel.h>

namespace dtp {

/**
 * sorting and filtering eventually
 */
class DataFrameQtSortModel : public QSortFilterProxyModel {
    QHash<int, QRegularExpression> _columnFilters;

   public:
    explicit DataFrameQtSortModel(QObject* parent = nullptr);

    void setColumnFilter(int column, const QRegularExpression& regex);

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
