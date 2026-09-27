#include "ColumnStatistics.h"

namespace dtp {

size32 NumericStatistics::summaryRowCount() {
    return 7;
}

ColumnType NumericStatistics::type() const {
    return numericColumn;
}

size32 StringStatistics::summaryRowCount() const {
    return static_cast<size32>(5 + commonValues.size());
}

ColumnType StringStatistics::type() const {
    return characterColumn;
}

size32 CategoryStatistics::summaryRowCount() const {
    return static_cast<size32>(3 + labels.size());
}

ColumnType CategoryStatistics::type() const {
    return categoryColumn;
}

size32 DateStatistics::summaryRowCount() {
    return 4;
}

ColumnType DateStatistics::type() const {
    return dateColumn;
}

}  // namespace dtp
