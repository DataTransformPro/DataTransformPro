#ifndef DTP_GLOBAL_H
#define DTP_GLOBAL_H
#include <cstdint>
#include <string>

namespace dtp {

typedef std::uint64_t size64;
typedef unsigned int size32;
typedef std::uint16_t size16;
typedef std::uint8_t size8;

constexpr const char* NA_DEFAULT = "NA";
constexpr const char* NA_DEFAULT_STR = NA_DEFAULT;

constexpr std::string EMPTY_STRING = "";

}  // namespace dtp

#endif
