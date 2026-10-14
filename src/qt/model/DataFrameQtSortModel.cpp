#include "DataFrameQtSortModel.h"

#include "DataFrameQtModel.h"
#include "TableUI.h"
#include "core/StrUtil.h"
#include "model/dataframe/DataFrame.h"

#include <cmath>
#include <cstdint>
#include <optional>
#include <type_traits>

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

// Value comparison for a numeric column. Cells that don't parse (NA, blanks, stray text) sort
// after every number in ascending order; nullopt when neither side parses, so the caller falls
// back to text comparison and keeps those cells in a stable, readable order.
template <typename T>
static std::optional<bool> numericLessThan(std::string_view left, std::string_view right) {
    std::optional<T> l = strutil::parseNumber<T>(left);
    std::optional<T> r = strutil::parseNumber<T>(right);
    if constexpr (std::is_floating_point_v<T>) {
        // from_chars accepts "nan", which compares false both ways and breaks the strict weak
        // ordering std::sort needs - treat it like any other unparsable cell
        if (l.has_value() && std::isnan(*l)) l.reset();
        if (r.has_value() && std::isnan(*r)) r.reset();
    }
    if (l.has_value() && r.has_value()) return *l < *r;
    if (l.has_value() != r.has_value()) return l.has_value();
    return std::nullopt;
}

// the row-number column displays locale-formatted text (e.g. "12,345"), which sorts wrong
// lexicographically once row counts span multiple digit groups - compare the underlying source
// row instead, since that's exactly what the row number is derived from.
bool DataFrameQtSortModel::lessThan(const QModelIndex& sourceLeft, const QModelIndex& sourceRight) const {
    if (sourceLeft.column() == dtp::ROWNUMBER_COLUMN && sourceRight.column() == dtp::ROWNUMBER_COLUMN) {
        return sourceLeft.row() < sourceRight.row();
    }

    // Compare raw cells instead of going through data(). During sort() they come from the
    // _sortKeys cache; re-sorts Qt triggers outside sort() (e.g. after a filter change) read them
    // directly. Numeric columns compare by value, so "9" sorts before "10".
    if (sortRole() == Qt::DisplayRole && sourceLeft.column() == sourceRight.column()) {
        const auto* model = dynamic_cast<const DataFrameQtModel*>(sourceModel());
        if (model != nullptr && model->dataFrame() != nullptr) {
            const DataFrame& df = *model->dataFrame();
            const int column = sourceLeft.column();
            const size64 dfColumn = static_cast<size64>(column - 1);  // -1 for the row-number column
            const std::string_view left = _sorting ? sortKey(df, sourceLeft.row(), column) : df.at(dfColumn, static_cast<size64>(sourceLeft.row()));
            const std::string_view right = _sorting ? sortKey(df, sourceRight.row(), column) : df.at(dfColumn, static_cast<size64>(sourceRight.row()));

            const DataFrameMetadataPtr meta = df.metadata();
            if (meta != nullptr && meta->isReady()) {
                const ColumnType type = meta->columnType(static_cast<size32>(dfColumn));
                if (type == integerColumn) {
                    if (const std::optional<bool> less = numericLessThan<std::int64_t>(left, right)) return *less;
                } else if (type == realColumn) {
                    if (const std::optional<bool> less = numericLessThan<double>(left, right)) return *less;
                }
            }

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

    // Check each column. The row itself is parsed only once - MemoryMap keeps a per-thread cursor
    // on the last row accessed, so later columns of the same row reuse it - but each data() call
    // still builds a QVariant/QString, so skip a column that can no longer change the outcome
    // (quick filter already matched and this column has no column filter),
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

// sets several column filters, re-filtering once, not once per column (each pass scans every row).
// An empty pattern removes that column's filter, so hasFilter() goes false once all are cleared.
void DataFrameQtSortModel::setColumnFilters(const QHash<int, QRegularExpression>& filters) {
    if (filters.isEmpty()) return;
    beginFilterChange();
    for (auto it = filters.constBegin(); it != filters.constEnd(); ++it) {
        if (it.value().pattern().isEmpty())
            _columnFilters.remove(it.key());
        else
            _columnFilters[it.key()] = it.value();
    }
    endFilterChange(Direction::Rows);
}

void DataFrameQtSortModel::clearFilter() {
    beginFilterChange();
    _columnFilters.clear();
    endFilterChange(Direction::Rows);
}

// true if the quick filter or any column filter is set, i.e. rows may be hidden
bool DataFrameQtSortModel::hasFilter() const {
    return !filterRegularExpression().pattern().isEmpty() || !_columnFilters.isEmpty();
}

}  // namespace dtp
