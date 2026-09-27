#include "TableUI.h"

namespace dtp {
constexpr std::string EMPTY_NAME = "";

// return header and single empty row
FilterTablePtr filterTable(const std::vector<std::string>& columnNames) {
    // column 0 is the UI-only row-number column (see DataFrameQtModel) - not part of the
    // dataframe itself, so it has no filter value, just a placeholder to keep column counts
    // aligned with dataFrameTable.
    std::vector<std::string> filterNames = columnNames;
    filterNames.insert(filterNames.begin(), EMPTY_NAME);
    return std::make_shared<FilterTable>(filterNames);
}
}  // namespace dtp