#ifndef DTP_CELL_H
#define DTP_CELL_H
#include "Global.h"

namespace dtp {

// cell in table
class CellPosition {
    size32 _x = 0;
    size32 _y = 0;
    size64 _hash = 0;

   public:
    CellPosition();

    CellPosition(size32 x, size32 y);

    CellPosition(const CellPosition& other) = default;

    CellPosition(CellPosition&& other) noexcept = default;

    CellPosition& operator=(const CellPosition& other) = default;

    CellPosition& operator=(CellPosition&& other) noexcept = default;

    size64 hash() const {
        return _hash;
    }

    size64 x() const {
        return _x;
    }

    size64 y() const {
        return _y;
    }

    void set(size32 x, size32 y);

    void setX(size32 x);

    void setY(size32 y);

    static size64 generateHash(size32 x, size32 y);
};

}  // namespace dtp

#endif
