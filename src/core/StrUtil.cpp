#include "StrUtil.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstring>
#include <string>
#include <vector>

namespace dtp {

namespace strutil {

bool equalsIgnoreCase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); i++) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    }
    return true;
}

std::string_view stripMatchingQuotes(std::string_view s, std::string_view quoteChars) {
    if (s.size() >= 2 && s.front() == s.back() && quoteChars.find(s.front()) != std::string_view::npos) {
        return s.substr(1, s.size() - 2);
    }
    return s;
}

void charToBuffer(size16 bufferSize, const char* source, char* dest) {
    if (bufferSize == 0 || !source || !dest) {
        if (dest && bufferSize) dest[0] = '\0';
        return;
    }

    size32 sourceSize = std::strlen(source);
    if (sourceSize < bufferSize)
        std::strcpy(dest, source);
    else {
        std::strncpy(dest, source, bufferSize);
        dest[bufferSize - 1] = '\0';
    }
}

bool isNumber(std::string_view data) {
    // empty strings or leading/trailing whitespace should return false
    if (data.empty()) return false;
    if (std::isspace(static_cast<unsigned char>(data.front())) || std::isspace(static_cast<unsigned char>(data.back()))) return false;

    // std::from_chars happily parses "nan"/"inf"/"infinity" (optionally signed) as valid doubles,
    // which would misclassify literal text values as numeric for CSV column-type detection
    std::string_view unsigned_ = data;
    if (unsigned_.front() == '+' || unsigned_.front() == '-') {
        unsigned_.remove_prefix(1);
    }
    if (equalsIgnoreCase(unsigned_, "nan") || equalsIgnoreCase(unsigned_, "inf") || equalsIgnoreCase(unsigned_, "infinity")) {
        return false;
    }

    // unlike std::stod, std::from_chars doesn't accept a leading '+', so strip it before parsing
    std::string_view toParse = data;
    if (toParse.front() == '+') {
        toParse.remove_prefix(1);
        // only one sign is allowed: from_chars would accept the '-' in "+-5"
        if (!toParse.empty() && toParse.front() == '-') return false;
    }

    // ensure all chars in string are digits as other things like 1p35.43 is parsed as an integer
    double value = 0;
    auto [ptr, ec] = std::from_chars(toParse.data(), toParse.data() + toParse.size(), value);
    return ec == std::errc{} && ptr == toParse.data() + toParse.size();
}

// Shared implementation for both public levenshteinDistance() overloads. Taking views costs
// the std::string callers nothing - std::string converts to std::string_view without copying.
int levenshteinDistanceImpl(std::string_view s1, std::string_view s2) {
    const size_t m = s1.length();
    const size_t n = s2.length();

    if (m > MAX_LEVENSHTEIN_LENGTH || n > MAX_LEVENSHTEIN_LENGTH) return -1;

    // Only the previous row is ever needed, so keep two rows of size (n+1) instead of the
    // full (m+1) * (n+1) matrix
    std::vector<size_t> previousRow(n + 1);
    std::vector<size_t> currentRow(n + 1);

    for (size_t j = 0; j <= n; ++j) {
        previousRow[j] = j;  // Distance from empty s1 to s2 prefix is j insertions
    }

    for (size_t i = 1; i <= m; ++i) {
        currentRow[0] = i;  // Distance from s1 prefix to empty s2 is i deletions

        for (size_t j = 1; j <= n; ++j) {
            // Cost of substitution is 0 if characters match, 1 otherwise
            const int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;

            currentRow[j] = std::min({
                previousRow[j] + 1,        // Deletion
                currentRow[j - 1] + 1,     // Insertion
                previousRow[j - 1] + cost  // Substitution/Match
            });
        }

        std::swap(previousRow, currentRow);
    }

    // After the final swap, the result lives in previousRow
    return previousRow[n];
}

/**
 * Not optimized for very large strings
 * The Levenshtein distance between a zero-length (empty) string and any other string is always equal to the length of the non-empty string
 * @param s1 may be zero length
 * @param s2 may be zero length
 * @return distance measure or -1 if strings are too long
 */
int levenshteinDistance(const std::string& s1, const std::string& s2) {
    return levenshteinDistanceImpl(s1, s2);
}

/**
 * Not optimized for very large strings
 * The Levenshtein distance between a zero-length (empty) string and any other string is always equal to the length of the non-empty string
 * @param s1 may be zero length
 * @param s2 may be zero length
 * @return distance measure or -1 if strings are too long
 */
int levenshteinDistance(std::string_view s1, std::string_view s2) {
    return levenshteinDistanceImpl(s1, s2);
}

std::string capitalize(std::string_view str) {
    if (str.empty()) return std::string(str);
    std::string capitalized(str);
    capitalized[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(capitalized[0])));
    return capitalized;
}

void ltrim(std::string& s) {
    s.erase(s.begin(), std::ranges::find_if(s, [](unsigned char ch) { return !::isspace(ch); }));
}

void rtrim(std::string& s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) { return !::isspace(ch); }).base(), s.end());
}

void trim(std::string& s) {
    rtrim(s);
    ltrim(s);
}

bool containsChar(std::string_view str, char c) {
    return str.find(c) != std::string_view::npos;
}

void replaceAll(std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) return;

    std::string result;
    result.reserve(str.size());

    size_t pos = 0, found;
    while ((found = str.find(from, pos)) != std::string::npos) {
        result.append(str, pos, found - pos);
        result.append(to);
        pos = found + from.size();
    }
    result.append(str, pos);
    str = std::move(result);
}

// lower-cases s in place, byte by byte with tolower (ASCII letters only) - no copy of the string is made
void toLowerInPlace(std::string& s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// returns new string
std::string toLower(const std::string& s) {
    std::string lower(s);
    toLowerInPlace(lower);
    return lower;
}

}

}  // namespace dtp
