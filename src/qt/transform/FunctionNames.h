#ifndef DTP_FUNCTIONNAMES_H
#define DTP_FUNCTIONNAMES_H

namespace dtp {
// string function names. Used as functionCombo item text, must match AddStringFunctionWidget.ui
inline constexpr const char* FUNC_APPEND = "append";
inline constexpr const char* FUNC_CAPITALIZE = "capitalize";
inline constexpr const char* FUNC_CONCATENATE = "concatenate";
inline constexpr const char* FUNC_IS_EMPTY = "isempty";
inline constexpr const char* FUNC_LENGTH = "length";
inline constexpr const char* FUNC_LOWERCASE = "lowercase";
inline constexpr const char* FUNC_PREPEND = "prepend";
inline constexpr const char* FUNC_REPLACE = "replace";
inline constexpr const char* FUNC_SUBSTRING = "substring";
inline constexpr const char* FUNC_TRIM = "trim";
inline constexpr const char* FUNC_TRIM_END = "trimend";
inline constexpr const char* FUNC_TRIM_START = "trimstart";
inline constexpr const char* FUNC_UPPERCASE = "uppercase";

inline constexpr const char* PARENT_STRING_FUNC = "string";
inline constexpr const char* PARENT_NUMERIC_FUNC = "numeric";
}  // namespace dtp

#endif  // DTP_FUNCTIONNAMES_H
