#ifndef DTP_MATH_HASH_H
#define DTP_MATH_HASH_H
#include <string_view>

#include "core/Global.h"

namespace dtp {

// accepts std::string, const char* and string_view alike without copying
size32 generateHash(std::string_view s);

size32 crc32(std::string_view bytes);

size64 crc64(std::string_view bytes);

}  // namespace dtp

#endif
