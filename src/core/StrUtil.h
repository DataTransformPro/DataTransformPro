#ifndef DTP_STRUTIL_H
#define DTP_STRUTIL_H
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

#include "Global.h"

namespace dtp {

namespace strutil {

constexpr size_t MAX_LEVENSHTEIN_LENGTH = 8192;

void charToBuffer(size16 bufferSize, const char* source, char* dest);

bool isNumber(std::string_view str);

int levenshteinDistance(const std::string& s1, const std::string& s2);

int levenshteinDistance(std::string_view s1, std::string_view s2);

std::string capitalize(std::string_view str);

void ltrim(std::string& s);

void rtrim(std::string& s);

void trim(std::string& s);

bool containsChar(std::string_view str, char c);

void replaceAll(std::string& str, const std::string& from, const std::string& to);

// lower case string in place FFS
void toLowerInPlace(std::string& s);

// returns new string
std::string toLower(const std::string& s);

bool equalsIgnoreCase(std::string_view a, std::string_view b);

// Strips a genuinely matching leading/trailing quote pair only, where the quote character
// is one of quoteChars - a lone or mismatched quote character (e.g. `"hello` with no
// closing quote, or `hello "world"` where the quotes don't wrap the whole string) is left
// as-is. Used for both cell values and header names so the two are quote-stripped
// consistently (which quote characters count as a "quote" may still differ between callers).
std::string_view stripMatchingQuotes(std::string_view s, std::string_view quoteChars = "\"'");

template <typename T>
concept Numeric = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;

template <Numeric T>
std::optional<T> parseNumber(std::string_view str) {
    T value{};
    auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
    if (ec != std::errc{} || ptr != str.data() + str.size()) return std::nullopt;
    return value;
}

}  // namespace strutil

}  // namespace dtp

#endif
