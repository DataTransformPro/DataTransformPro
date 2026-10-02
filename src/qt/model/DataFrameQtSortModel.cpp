#include "DataFrameQtSortModel.h"

#include "TableUI.h"

namespace dtp {

DataFrameQtSortModel::DataFrameQtSortModel(QObject* parent) : QSortFilterProxyModel(parent) {
}

void DataFrameQtSortModel::sort(int column, Qt::SortOrder order) {
    if (column == dtp::ROWNUMBER_COLUMN && this->sortRole() == Qt::InitialSortOrderRole)
        QSortFilterProxyModel::sort(column, Qt::AscendingOrder);
    else
        QSortFilterProxyModel::sort(column, order);
}

// the row-number column displays locale-formatted text (e.g. "12,345"), which sorts wrong
// lexicographically once row counts span multiple digit groups - compare the underlying source
// row instead, since that's exactly what the row number is derived from.
bool DataFrameQtSortModel::lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const {
    if (sourceLeft.column() == dtp::ROWNUMBER_COLUMN && sourceRight.column() == dtp::ROWNUMBER_COLUMN) {
        return sourceLeft.row() < sourceRight.row();
    }
    return QSortFilterProxyModel::lessThan(sourceLeft, sourceRight);
}

bool DataFrameQtSortModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const {
    int columnCount = sourceModel()->columnCount();
    QRegularExpression quickRegex = filterRegularExpression();

    bool hasQuickFilter = !quickRegex.pattern().isEmpty();
    bool hasColumnFilters = !_columnFilters.isEmpty();

    // If no filters are active, accept all rows
    if (!hasQuickFilter && !hasColumnFilters) {
        return true;
    }

    bool quickFilterMatched = false;
    bool allColumnFiltersMatched = true;

    // Check each column. sourceModel()->data() parses and type-converts the raw cell on every
    // call, so skip it for a column that can no longer change the outcome (quick filter already matched
    // and this column has no column filter),
    // and stop scanning the row entirely once the outcome is decided either way.
    for (int col = 0; col < columnCount; ++col) {
        // row-number column is display-only, not part of the dataframe - never search/filter on it
        if (col == dtp::ROWNUMBER_COLUMN) continue;

        bool needQuickCheck = hasQuickFilter && !quickFilterMatched;
        bool needColumnCheck = hasColumnFilters && allColumnFiltersMatched && _columnFilters.contains(col);
        if (!needQuickCheck && !needColumnCheck) continue;

        QModelIndex index = sourceModel()->index(sourceRow, col, sourceParent);
        QString data = sourceModel()->data(index).toString();

        // Check quick filter match in any column
        if (needQuickCheck && data.contains(quickRegex)) {
            quickFilterMatched = true;
        }

        // Check column-specific filter
        if (needColumnCheck) {
            const auto filterIt = _columnFilters.constFind(col);  // no per-cell copy of the regex
            if (filterIt != _columnFilters.constEnd() && !filterIt->pattern().isEmpty() && !data.contains(*filterIt)) {
                allColumnFiltersMatched = false;
            }
        }

        if (hasColumnFilters && !allColumnFiltersMatched) break;                  // rejected regardless
        if (!hasColumnFilters && (!hasQuickFilter || quickFilterMatched)) break;  // nothing left to check
    }

    // Accept row if:
    // 1. Quick filter matches (if active), AND
    // 2. All active column filters match
    bool quickFilterResult = !hasQuickFilter || quickFilterMatched;
    bool columnFilterResult = !hasColumnFilters || allColumnFiltersMatched;

    return quickFilterResult && columnFilterResult;
}

void DataFrameQtSortModel::setColumnFilter(int column, const QRegularExpression& regex) {
    _columnFilters[column] = regex;
    endFilterChange();
}

void DataFrameQtSortModel::clearFilter() {
    _columnFilters.clear();
    endFilterChange();
}

// true if the quick filter or any column filter is set, i.e. rows may be hidden
bool DataFrameQtSortModel::hasFilter() const {
    return !filterRegularExpression().pattern().isEmpty() || !_columnFilters.isEmpty();
}

}  // namespace dtp
