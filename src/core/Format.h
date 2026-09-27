#ifndef DTP_FORMAT_H
#define DTP_FORMAT_H
#include <format>
#include <string>
#include <utility>

namespace dtp {

// compile-time checked format string
template <typename... Args>
using format_string_t = std::format_string<Args...>;

// std::format wrapper; named differently to avoid ADL clashes with std::format
template <typename... Args>
std::string formatString(format_string_t<Args...> fmt, Args&&... args) {
    return std::vformat(fmt.get(), std::make_format_args(args...));
}

}  // namespace dtp

#endif
