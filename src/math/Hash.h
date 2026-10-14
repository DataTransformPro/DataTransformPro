#ifndef DTP_MATH_HASH_H
#define DTP_MATH_HASH_H
#include <cstddef>
#include <functional>
#include <string_view>

#include "core/Global.h"

namespace dtp {

// lets string-keyed unordered maps be searched with a std::string_view without building a std::string
struct TransparentStringHash {
    using is_transparent = void;

    std::size_t operator()(std::string_view s) const {
        return std::hash<std::string_view>{}(s);
    }
};

// accepts std::string, const char* and string_view alike without copying
size32 generateHash(std::string_view s);

size32 crc32(std::string_view bytes);

size64 crc64(std::string_view bytes);

}  // namespace dtp

#endif
