#ifndef DTP_FIELDICON_H
#define DTP_FIELDICON_H

#include "model/dataframe/Column.h"

#include <QIcon>
#include <QSize>

namespace dtp {

// size of the field type icons (image/field_*.png)
inline constexpr QSize fieldIconSize(20, 16);

// icon for a field type. types without their own icon (category, date) use the text icon
QIcon fieldIcon(ColumnType type);

}  // namespace dtp

#endif  // DTP_FIELDICON_H
