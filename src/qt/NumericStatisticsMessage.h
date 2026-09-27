#ifndef DTP_NUMSTATISTICSMESSAGE_H
#define DTP_NUMSTATISTICSMESSAGE_H
#include "ColumnDataMessage.h"
#include "model/dataframe/ColumnStatistics.h"
#include "core/MessageTypes.h"

namespace dtp {

/*
 * stats for a single column
 * TODO not a data frame message subclass?
 */
class NumericStatisticsMessage final : public ColumnDataMessage<NumericStatisticsPtr> {
   public:
    NumericStatisticsMessage(const Id& dataframe, size32 column, const NumericStatisticsPtr& s);

    ~NumericStatisticsMessage() override = default;

    NumericStatisticsPtr statistics() const {
        return value();
    }

    static constexpr unsigned typeID = NUMERIC_STATISTICS_MESSAGE;
};

}  // namespace dtp

#endif
