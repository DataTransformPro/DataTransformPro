#ifndef DTP_UI_H
#define DTP_UI_H

#include "qt/FilterTable.h"

namespace dtp {
// int, not size32: compared against QModelIndex::column() / header section values, which are int
constexpr int ROWNUMBER_COLUMN = 0;

FilterTablePtr filterTable(const std::vector<std::string>& columnNames);
}  // namespace dtp
#endif