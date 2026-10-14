#ifndef DTP_FILTERQTMODEL_H
#define DTP_FILTERQTMODEL_H
#include "DataFrameQtModel.h"
#include "qt/FilterTable.h"

namespace dtp {
// Used for row filters. Has single row. All data stored as strings and converted to search filter on focus lost
class FilterQtModel : public QAbstractTableModel {
    Q_OBJECT

    dtp::FilterTablePtr _filterTable;

   public:
    explicit FilterQtModel(const dtp::FilterTablePtr& filterTable, QObject* parent = nullptr);

    bool setData(const QModelIndex& index, const QVariant& value, int role) override;

    void clearRow();

    int rowCount(const QModelIndex& parent) const override;
    int columnCount(const QModelIndex& parent) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;

    FilterQtModel(const FilterQtModel&) = delete;

    FilterQtModel(FilterQtModel&&) = delete;

    FilterQtModel& operator=(const FilterQtModel&) = delete;

    FilterQtModel& operator=(FilterQtModel&&) = delete;
};
}  // namespace dtp
#endif