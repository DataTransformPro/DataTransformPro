#ifndef DTP_GLOBAL_H
#define DTP_GLOBAL_H
#include <cstdint>
#include <string>
#include <string_view>

namespace dtp {

using size64 = std::uint64_t;
using int64 = std::int64_t;  // signed 64-bit on every platform; use instead of `long`, which is 32-bit on Windows
using size32 = unsigned int;
using size16 = std::uint16_t;
using size8 = std::uint8_t;

inline constexpr std::string_view NA_DEFAULT = "NA";
inline constexpr std::string_view NA_DEFAULT_STR = NA_DEFAULT;

inline const std::string EMPTY_STRING = "";

}  // namespace dtp

#endif
