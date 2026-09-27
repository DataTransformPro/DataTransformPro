#include "StringStatisticsMessage.h"

namespace dtp {

StringStatisticsMessage::StringStatisticsMessage(const Id& dataframe, size32 column, const StringStatisticsPtr& s)
    : ColumnDataMessage(dataframe, column, s, STRING_STATISTICS_MESSAGE) {
}

}  // namespace dtp
