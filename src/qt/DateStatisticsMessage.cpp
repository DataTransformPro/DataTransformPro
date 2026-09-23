#include "DateStatisticsMessage.h"

DateStatisticsMessage::DateStatisticsMessage(const Id& dataframe, size32 column, const DateStatisticsPtr& s)
    : ColumnDataMessage(dataframe, column, s, DATE_STATISTICS_MESSAGE) {
}
