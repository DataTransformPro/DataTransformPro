#include "StringFunction.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>

#include "core/StrUtil.h"

namespace dtp {

std::string concatenate(std::string_view input1, std::string_view input2) {
    std::string result;
    result.reserve(input1.size() + input2.size());
    result.append(input1);
    result.append(input2);
    return result;
}

std::string stripChar(std::string_view input1, std::string_view removeChar) {
    return replace(input1, removeChar, "");
}

std::string replace(std::string_view input, std::string_view match, std::string_view replace, bool caseSensitive, bool replaceAll) {
    if (match.empty()) {
        return std::string(input);
    }

    // ASCII lower-casing keeps byte positions, so offsets found in the lowered copy are valid in input
    const std::string haystack = caseSensitive ? std::string(input) : strutil::toLower(std::string(input));
    const std::string needle = caseSensitive ? std::string(match) : strutil::toLower(std::string(match));

    std::string result;
    result.reserve(input.size());
    size_t pos = 0;
    size_t found = 0;
    while ((found = haystack.find(needle, pos)) != std::string::npos) {
        result.append(input.substr(pos, found - pos));
        result.append(replace);
        pos = found + needle.size();
        if (!replaceAll) {
            break;
        }
    }
    result.append(input.substr(pos));
    return result;
}

std::string substring(std::string_view input, size32 start, size32 end) {
    if (start >= input.size() || end <= start) {
        return {};
    }
    return std::string(input.substr(start, end - start));
}

std::string append(std::string_view input, std::string_view suffix) {
    return concatenate(input, suffix);
}

std::string prepend(std::string_view input, std::string_view prefix) {
    return concatenate(prefix, input);
}

std::string uppercase(std::string_view input) {
    std::string result(input);
    for (char& c : result) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return result;
}

std::string lowercase(std::string_view input) {
    std::string result(input);
    strutil::toLowerInPlace(result);
    return result;
}

std::string capitalize(std::string_view input) {
    return strutil::capitalize(input);
}

size32 length(std::string_view input) {
    return static_cast<size32>(input.size());
}

bool isEmpty(std::string_view input) {
    return input.empty();
}

std::string trimFront(std::string_view input) {
    std::string result(input);
    strutil::ltrim(result);
    return result;
}

std::string trimBack(std::string_view input) {
    std::string result(input);
    strutil::rtrim(result);
    return result;
}

std::string trim(std::string_view input) {
    std::string result(input);
    strutil::trim(result);
    return result;
}

int toInteger(std::string_view input) {
    return toNumber<int>(input);
}

double toReal(std::string_view input) {
    return toNumber<double>(input);
}

bool toBool(std::string_view input) {
    // keep in sync with BooleanColumnConverter (classify) and Column.cpp
    static constexpr std::string_view TRUTHY[] = {"true", "t", "yes", "y", "1"};
    static constexpr std::string_view FALSY[] = {"false", "f", "no", "n", "0"};

    for (const std::string_view token : TRUTHY) {
        if (strutil::equalsIgnoreCase(input, token)) {
            return true;
        }
    }
    for (const std::string_view token : FALSY) {
        if (strutil::equalsIgnoreCase(input, token)) {
            return false;
        }
    }
    throw std::invalid_argument("'" + std::string(input) + "' is not a boolean");
}

}  // namespace dtp
