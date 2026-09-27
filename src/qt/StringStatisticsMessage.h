#ifndef DTP_STRINGSTATISTICSMESSAGE_H
#define DTP_STRINGSTATISTICSMESSAGE_H
#include "ColumnDataMessage.h"
#include "model/dataframe/ColumnStatistics.h"
#include "core/MessageTypes.h"

namespace dtp {

/*
 * stats for a single column
 * TODO not a data frame message subclass?
 */
class StringStatisticsMessage final : public ColumnDataMessage<StringStatisticsPtr> {
   public:
    StringStatisticsMessage(const Id& dataframe, size32 column, const StringStatisticsPtr& s);

    ~StringStatisticsMessage() override = default;

    StringStatisticsPtr statistics() const {
        return value();
    }

    static constexpr unsigned typeID = STRING_STATISTICS_MESSAGE;
};

}  // namespace dtp

#endif
