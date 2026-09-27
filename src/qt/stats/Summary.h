#ifndef DTP_SUMMARY_H
#define DTP_SUMMARY_H
#include "model/dataframe/ColumnStatistics.h"

namespace dtp {

// summary of selected cells
void selectedCellSummary(NumericStatistics& statistics, const std::vector<double>& items);

}  // namespace dtp

#endif
