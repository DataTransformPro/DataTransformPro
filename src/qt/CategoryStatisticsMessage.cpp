#include "CategoryStatisticsMessage.h"

namespace dtp {

CategoryStatisticsMessage::CategoryStatisticsMessage(const Id& dataframe, size32 column, const CategoryStatisticsPtr& s)
    : ColumnDataMessage(dataframe, column, s, CATEGORY_STATISTICS_MESSAGE) {
}

}  // namespace dtp
