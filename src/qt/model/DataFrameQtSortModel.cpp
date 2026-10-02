#include "DataFrameQtSortModel.h"

#include "DataFrameQtModel.h"
#include "TableUI.h"
#include "model/dataframe/DataFrame.h"

namespace dtp {

DataFrameQtSortModel::DataFrameQtSortModel(QObject* parent) : QSortFilterProxyModel(parent) {
}

void DataFrameQtSortModel::sort(int column, Qt::SortOrder order) {
    _sorting = true;
    _sortKeyColumn = -1;

    if (column == dtp::ROWNUMBER_COLUMN && this->sortRole() == Qt::InitialSortOrderRole)
        QSortFilterProxyModel::sort(column, Qt::AscendingOrder);
    else
        QSortFilterProxyModel::sort(column, order);

    // release the cache - it costs 16 bytes per row and its views are only safe while the
    // MemoryMap isn't reloaded, which can't happen during the synchronous sort above
    _sorting = false;
    _sortKeyColumn = -1;
    std::vector<std::string_view>().swap(_sortKeys);
}

std::string_view DataFrameQtSortModel::sortKey(const DataFrame& df, int sourceRow, int sourceColumn) const {
    const size64 dfColumn = static_cast<size64>(sourceColumn - 1);  // -1 for the row-number column
    if (_sortKeyColumn != sourceColumn) {
        _sortKeys.assign(static_cast<size64>(sourceModel()->rowCount()), std::string_view{});
        _sortKeyColumn = sourceColumn;
    }
    if (sourceRow < 0 || static_cast<size64>(sourceRow) >= _sortKeys.size()) return df.at(dfColumn, static_cast<size64>(sourceRow));

    std::string_view& key = _sortKeys[static_cast<size64>(sourceRow)];
    if (key.data() == nullptr) key = df.at(dfColumn, static_cast<size64>(sourceRow));
    return key;
}

// the row-number column displays locale-formatted text (e.g. "12,345"), which sorts wrong
// lexicographically once row counts span multiple digit groups - compare the underlying source
// row instead, since that's exactly what the row number is derived from.
bool DataFrameQtSortModel::lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const {
    if (sourceLeft.column() == dtp::ROWNUMBER_COLUMN && sourceRight.column() == dtp::ROWNUMBER_COLUMN) {
        return sourceLeft.row() < sourceRight.row();
    }

    // During sort(), compare cached raw cells instead of going through data() - see _sortKeys.
    // Re-sorts Qt triggers outside sort() (e.g. after a filter change) take the uncached path.
    if (_sorting && sortRole() == Qt::DisplayRole && sourceLeft.column() == sourceRight.column()) {
        const auto* model = dynamic_cast<const DataFrameQtModel*>(sourceModel());
        if (model != nullptr && model->dataFrame() != nullptr) {
            const DataFrame& df = *model->dataFrame();
            const std::string_view left = sortKey(df, sourceLeft.row(), sourceLeft.column());
            const std::string_view right = sortKey(df, sourceRight.row(), sourceRight.column());
            const QString l = QString::fromUtf8(left.data(), static_cast<qsizetype>(left.size()));
            const QString r = QString::fromUtf8(right.data(), static_cast<qsizetype>(right.size()));
            // the same rule QSortFilterProxyModel::lessThan applies to QString display data
            return isSortLocaleAware() ? l.localeAwareCompare(r) < 0 : l.compare(r, sortCaseSensitivity()) < 0;
        }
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
