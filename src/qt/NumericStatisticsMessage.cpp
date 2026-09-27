#include "NumericStatisticsMessage.h"

namespace dtp {

NumericStatisticsMessage::NumericStatisticsMessage(const Id& dataframe, size32 column, const NumericStatisticsPtr& s)
    : ColumnDataMessage(dataframe, column, s, NUMERIC_STATISTICS_MESSAGE) {
}

}  // namespace dtp
