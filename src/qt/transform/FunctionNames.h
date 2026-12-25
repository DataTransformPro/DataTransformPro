#ifndef DTP_FUNCTIONNAMES_H
#define DTP_FUNCTIONNAMES_H
#include <string_view>

namespace dtp {
// string function names. Used as functionCombo item text, must match AddStringFunctionWidget.ui
inline constexpr std::string_view FUNC_APPEND = "append";
inline constexpr std::string_view FUNC_CAPITALIZE = "capitalize";
inline constexpr std::string_view FUNC_CONCATENATE = "concatenate";
inline constexpr std::string_view FUNC_IS_EMPTY = "isempty";
inline constexpr std::string_view FUNC_LENGTH = "length";
inline constexpr std::string_view FUNC_LOWERCASE = "lowercase";
inline constexpr std::string_view FUNC_PREPEND = "prepend";
inline constexpr std::string_view FUNC_REPLACE = "replace";
inline constexpr std::string_view FUNC_SUBSTRING = "substring";
inline constexpr std::string_view FUNC_TRIM = "trim";
inline constexpr std::string_view FUNC_TRIM_END = "trimend";
inline constexpr std::string_view FUNC_TRIM_START = "trimstart";
inline constexpr std::string_view FUNC_UPPERCASE = "uppercase";

inline constexpr std::string_view PARENT_STRING_FUNC = "string";
inline constexpr std::string_view PARENT_NUMERIC_FUNC = "numeric";
}  // namespace dtp

#endif  // DTP_FUNCTIONNAMES_H
