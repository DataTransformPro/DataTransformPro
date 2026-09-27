#include "KernelDataMessage.h"

namespace dtp {

KernelDataMessage::KernelDataMessage(const Id& dataframe, size32 column, const std::string& columnName, const DensityVectorPtr& kde)
    : ColumnDataMessage(dataframe, column, kde, KERNEL_DATA_MESSAGE), _columnName(columnName) {
}

}  // namespace dtp
