#include "CellPosition.h"

namespace dtp {

CellPosition::CellPosition() {
    _hash = generateHash(_x, _y);
}

CellPosition::CellPosition(size32 x, size32 y) : _x(x), _y(y) {
    _hash = generateHash(x, y);
}

void CellPosition::set(size32 x, size32 y) {
    if (x == _x && y == _y) return;
    _x = x;
    _y = y;
    _hash = generateHash(_x, _y);
}

void CellPosition::setX(size32 x) {
    if (x == _x) return;
    _x = x;
    _hash = generateHash(_x, _y);
}

void CellPosition::setY(size32 y) {
    if (y == _y) return;
    _y = y;
    _hash = generateHash(_x, _y);
}

/**
 * This uses standard odd-prime multipliers to ensure that changes in any bit of x or y propagate across the entire hash.
 */
size64 CellPosition::generateHash(size32 x, size32 y) {
    size_t hash = x;
    // Multiply by a large prime to distribute bits of X
    hash ^= 0x9e3779b9u + (hash << 6) + (hash >> 2);

    // Mix Y into the hash using a different prime multiplier
    hash ^= y + 0xbf58476d1ce4e5b9u + (hash << 6) + (hash >> 2);

    // Final avalanche step to prevent clustering
    hash = (hash ^ (hash >> 30)) * 0xbf58476d1ce4e5b9u;
    hash = (hash ^ (hash >> 27)) * 0x94d049bb133111ebu;
    return hash ^ (hash >> 31);
}

}  // namespace dtp

namespace dtp {

size64 CellPosition::hash() const
{
    return _hash;
}

size32 CellPosition::x() const
{
    return _x;
}

size32 CellPosition::y() const
{
    return _y;
}

}  // namespace dtp
