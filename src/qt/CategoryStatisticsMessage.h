#ifndef DTP_CATEGORYSTATISTICSMESSAGE_H
#define DTP_CATEGORYSTATISTICSMESSAGE_H
#include "ColumnDataMessage.h"
#include "core/MessageTypes.h"
#include "model/dataframe/ColumnStatistics.h"

namespace dtp {

class CategoryStatisticsMessage final : public ColumnDataMessage<CategoryStatisticsPtr> {
   public:
    CategoryStatisticsMessage(const Id& dataframe, size32 column, const CategoryStatisticsPtr& s);

    CategoryStatisticsPtr statistics() const {
        return value();
    }

    static constexpr unsigned typeID = CATEGORY_STATISTICS_MESSAGE;
};

}  // namespace dtp

#endif
