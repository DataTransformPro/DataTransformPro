#include "FieldIcon.h"

namespace dtp {

QIcon fieldIcon(const ColumnType type) {
    switch (type) {
        case booleanColumn:
            return QIcon(":/image/field_boolean.png");
        case integerColumn:
            return QIcon(":/image/field_integer.png");
        case realColumn:
        case numericColumn:
            return QIcon(":/image/field_real.png");
        default:
            return QIcon(":/image/field_text.png");
    }
}

}  // namespace dtp
