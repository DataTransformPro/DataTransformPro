#ifndef DTP_PROPERTYTABLE_H
#define DTP_PROPERTYTABLE_H
#include <QTableWidget>

#include "model/dataframe/ColumnStatistics.h"

namespace dtp {

// formats per-column statistics into the main window's two column property table.
// Rows are appended as they are written, so no row count has to be computed up front.

void setPropertyTableColumnNames(QTableWidget* table);

void showPropertyTable(QTableWidget* table, const NumericStatisticsPtr& stats);

void showPropertyTable(QTableWidget* table, const StringStatisticsPtr& stats);

void showPropertyTable(QTableWidget* table, const CategoryStatisticsPtr& stats);

void showPropertyTable(QTableWidget* table, const DateStatisticsPtr& stats);

}  // namespace dtp

#endif
