
#ifndef DTP_STRINGFUNCTION_H
#define DTP_STRINGFUNCTION_H
#include "core/Global.h"
#include "core/StrUtil.h"

#include <charconv>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

// functions used in Function step to convert one field to another, using string operators


namespace dtp {

std::string concatenate(std::string_view input1, std::string_view input2);

// removes every occurrence of removeChar, which may be a multi-byte UTF-8 character such as "é".
// Case sensitive; an empty removeChar returns input1 unchanged.
std::string stripChar(std::string_view input1, std::string_view removeChar);

std::string replace(std::string_view input, std::string_view match, std::string_view replace, bool caseSensitive = true, bool replaceAll = true);

// characters in [start, end); end past the input is clamped, start past the input or end <= start gives ""
std::string substring(std::string_view input, size32 start, size32 end);

std::string append(std::string_view input, std::string_view suffix);

std::string prepend(std::string_view input, std::string_view prefix);

std::string uppercase(std::string_view input);

std::string lowercase(std::string_view input);

// first letter to upper case
std::string capitalize(std::string_view input);

size32 length(std::string_view input);

bool isEmpty(std::string_view input);

// whitespace removal
std::string trimFront(std::string_view input);

std::string trimBack(std::string_view input);

std::string trim(std::string_view input);

// conversions parse the whole input, with no whitespace trimming (use trim() first) and one optional leading '+'.
// Throw std::invalid_argument if the input is not a value of that type, std::out_of_range if it does not fit.
// Floating point T also accepts "nan"/"inf", as RealColumnConverter does.
template <strutil::Numeric T>
T toNumber(std::string_view input) {
    constexpr const char* typeName = std::integral<T> ? "an integer" : "a real number";
    // std::from_chars rejects a leading '+'; skip one, but not before a second sign ("+-1" stays invalid)
    std::string_view number = input;
    if (number.size() > 1 && number[0] == '+' && number[1] != '-' && number[1] != '+') {
        number.remove_prefix(1);
    }
    T value{};
    const auto [ptr, ec] = std::from_chars(number.data(), number.data() + number.size(), value);
    if (ec == std::errc::result_out_of_range) {
        throw std::out_of_range("'" + std::string(input) + "' is out of range for " + typeName);
    }
    // the ptr check rejects trailing text, eg. "12abc"
    if (ec != std::errc{} || ptr != number.data() + number.size()) {
        throw std::invalid_argument("'" + std::string(input) + "' is not " + typeName);
    }
    return value;
}

int toInteger(std::string_view input);

double toReal(std::string_view input);

// case insensitive: true/t/yes/y/1 and false/f/no/n/0, as BooleanColumnConverter does
bool toBool(std::string_view input);

}
#endif  // DTP_STRINGFUNCTION_H
