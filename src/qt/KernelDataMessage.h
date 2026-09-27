#ifndef DTP_KERNEL_DATA_MESSAGE_H
#define DTP_KERNEL_DATA_MESSAGE_H
#include "ColumnDataMessage.h"
#include "model/dataframe/ColumnStatistics.h"
#include "core/MessageTypes.h"
#include "math/KdePoint.h"

namespace dtp {

/*
 * stats for a single column
 * TODO not a data frame message subclass?
 */
class KernelDataMessage final : public ColumnDataMessage<DensityVectorPtr> {
    std::string _columnName;

   public:
    KernelDataMessage(const Id& dataframe, size32 column, const std::string& columnName, const DensityVectorPtr& kde);

    ~KernelDataMessage() override = default;

    DensityVectorPtr curve() const {
        return value();
    }

    const std::string& columnName() const {
        return _columnName;
    }

    static constexpr unsigned typeID = KERNEL_DATA_MESSAGE;
};

}  // namespace dtp

#endif
