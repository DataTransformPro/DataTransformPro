#ifndef DTP_CSVMEMORYMAP_H
#define DTP_CSVMEMORYMAP_H
#include <span>
#include <vector>

#include "core/Global.h"

namespace dtp {

namespace csv {

// Parses one CSV line from a memory-mapped buffer starting at `pos`.
// `startCols` is always cleared on entry, then populated with the byte offset
// of each field's start. Returns the first byte of the next line, or `map.size()`
// if the end of the buffer is reached without a trailing newline.
// Quotes and leading spaces are preserved in the raw offsets — callers handle stripping.
size64 parseLine(std::span<const unsigned char> map, size64 pos, char delimiter, std::vector<size64>& startCols);

}  // namespace csv

}  // namespace dtp

#endif
