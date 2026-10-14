#include "FilterQtModel.h"
#include "TableUI.h"

namespace dtp {
FilterQtModel::FilterQtModel(const FilterTablePtr& filterTable, QObject* parent) : QAbstractTableModel(parent), _filterTable(filterTable) {
}

// set all data as string for filter row
bool FilterQtModel::setData(const QModelIndex& index, const QVariant& value, int role) {
    if (role == Qt::EditRole) {
        _filterTable->setFilterValue(index.column(), value.toString());
        emit dataChanged(index, index);
        return true;
    }
    return QAbstractTableModel::setData(index, value, role);
}

void FilterQtModel::clearRow() {
    _filterTable->clearValues();
    // Notify views that the data has changed - redraw
    const QModelIndex topLeft = this->index(0, 0);
    const QModelIndex bottomRight = this->index(0, _filterTable->columnCount() - 1);
    emit dataChanged(topLeft, bottomRight);
}

int FilterQtModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return 1;
}

int FilterQtModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return _filterTable->columnCount();
}

QVariant FilterQtModel::data(const QModelIndex& index, int role) const {
    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        return _filterTable->filterValue(index.column());
    }
    return QVariant();
}

Qt::ItemFlags FilterQtModel::flags(const QModelIndex& index) const {
    Qt::ItemFlags flags = Qt::ItemIsEnabled;
    // row-number column is display-only, not part of the dataframe - no filter value to enter;
    // the invalid (root) index is never editable either
    if (index.isValid() && index.column() != ROWNUMBER_COLUMN) flags |= Qt::ItemIsEditable | Qt::ItemIsSelectable;
    return flags;
}
}  // namespace dtp