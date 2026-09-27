#ifndef DTP_DATESTATISTICSMESSAGE_H
#define DTP_DATESTATISTICSMESSAGE_H
#include "ColumnDataMessage.h"
#include "core/MessageTypes.h"
#include "model/dataframe/ColumnStatistics.h"

namespace dtp {

class DateStatisticsMessage final : public ColumnDataMessage<DateStatisticsPtr> {
   public:
    DateStatisticsMessage(const Id& dataframe, size32 column, const DateStatisticsPtr& s);

    DateStatisticsPtr statistics() const {
        return value();
    }

    static constexpr unsigned typeID = DATE_STATISTICS_MESSAGE;
};

}  // namespace dtp

#endif
