#include <catch2/catch_test_macros.hpp>
#include <cstring>
#include "core/StrUtil.h"

using namespace dtp;

TEST_CASE("basic str copy", "[Str Util]") {
    char buf[20];
    strutil::charToBuffer(20, "hello", buf);
    REQUIRE(std::strcmp("hello", buf) == 0);
}

TEST_CASE("str copy buffer too small", "[Str Util]") {
    char buf[4];
    strutil::charToBuffer(4, "hello", buf);
    REQUIRE(std::strcmp("hel", buf) == 0);
}

TEST_CASE("str copy multiple", "[Str Util]") {
    char buf[20];
    strutil::charToBuffer(20, "hello", buf);
    strutil::charToBuffer(20, "be", buf);
    strutil::charToBuffer(20, "funnyman", buf);
    REQUIRE(std::strcmp("funnyman", buf) == 0);
}

TEST_CASE("isNumber integer", "[Str Util]") {
    REQUIRE(strutil::isNumber("+5") == true);
    REQUIRE(strutil::isNumber("-5") == true);
    REQUIRE(strutil::isNumber("+-5") == false);
    REQUIRE(strutil::isNumber("+") == false);
    REQUIRE(strutil::isNumber("34") == true);
    REQUIRE(strutil::isNumber("a34") == false);
    REQUIRE(strutil::isNumber("34v") == false);
    REQUIRE(strutil::isNumber("") == false);
    REQUIRE(strutil::isNumber("1,400") == false);
}

TEST_CASE("isNumber real", "[Str Util]") {
    REQUIRE(strutil::isNumber("1.400") == true);
    REQUIRE(strutil::isNumber("0.0") == true);
}

// Regression: std::stod happily parses "nan"/"inf"/"infinity" as valid doubles, which would
// misclassify these literal text values as numeric for CSV column-type detection.
TEST_CASE("isNumber rejects nan/inf literals", "[Str Util]") {
    REQUIRE(strutil::isNumber("nan") == false);
    REQUIRE(strutil::isNumber("NaN") == false);
    REQUIRE(strutil::isNumber("NAN") == false);
    REQUIRE(strutil::isNumber("-nan") == false);
    REQUIRE(strutil::isNumber("+nan") == false);

    REQUIRE(strutil::isNumber("inf") == false);
    REQUIRE(strutil::isNumber("Inf") == false);
    REQUIRE(strutil::isNumber("INF") == false);
    REQUIRE(strutil::isNumber("-inf") == false);
    REQUIRE(strutil::isNumber("+inf") == false);

    REQUIRE(strutil::isNumber("infinity") == false);
    REQUIRE(strutil::isNumber("Infinity") == false);
    REQUIRE(strutil::isNumber("-infinity") == false);
    REQUIRE(strutil::isNumber("+infinity") == false);
}

TEST_CASE("isNumber whitespace", "[Str Util]") {
    REQUIRE(strutil::isNumber(" 34") == false);
    REQUIRE(strutil::isNumber("34 ") == false);
    REQUIRE(strutil::isNumber(" 34 ") == false);
    REQUIRE(strutil::isNumber("\t34") == false);
    REQUIRE(strutil::isNumber("34\n") == false);
    REQUIRE(strutil::isNumber(" ") == false);
}

TEST_CASE("levenshteinDistance - basic", "[Str Util]") {
    const std::string left = "serge";
    const std::string right = "123";
    const std::string left2  = "45634347";
    int dist = strutil::levenshteinDistance(left, right);
    REQUIRE(dist == 5);
    dist = strutil::levenshteinDistance(left2, right);
    REQUIRE(dist == 7);
}

TEST_CASE("levenshteinDistance - one empty", "[Str Util]") {
    const std::string empty;
    const std::string right = "123";
    const std::string left = "aa";
    int dist = strutil::levenshteinDistance(empty, right);
    REQUIRE(dist == 3);
    dist = strutil::levenshteinDistance(left, empty);
    REQUIRE(dist == 2);
}

TEST_CASE("levenshteinDistance - both empty", "[Str Util]") {
    const std::string empty;
    int dist = strutil::levenshteinDistance(empty, empty);
    REQUIRE(dist == 0);
}

TEST_CASE("levenshteinDistance - string too large", "[Str Util]") {
    const std::string tooLong(strutil::MAX_LEVENSHTEIN_LENGTH + 1, 'A');
    const std::string empty;
    int dist = strutil::levenshteinDistance(tooLong, empty);
    REQUIRE(dist == -1);
    dist = strutil::levenshteinDistance(empty, tooLong);
    REQUIRE(dist == -1);
}

// The std::string_view overload is a second, independent copy of the algorithm rather than a
// wrapper around the std::string one, so it needs its own coverage of the same cases. A
// std::string_view argument selects it unambiguously - the std::string constructor from a
// view is explicit, so the const std::string& overload is not viable for these calls.
TEST_CASE("levenshteinDistance (string_view) - basic", "[Str Util]") {
    const std::string_view left = "serge";
    const std::string_view right = "123";
    const std::string_view left2 = "45634347";
    int dist = strutil::levenshteinDistance(left, right);
    REQUIRE(dist == 5);
    dist = strutil::levenshteinDistance(left2, right);
    REQUIRE(dist == 7);
}

TEST_CASE("levenshteinDistance (string_view) - one empty", "[Str Util]") {
    const std::string_view empty;
    const std::string_view right = "123";
    const std::string_view left = "aa";
    int dist = strutil::levenshteinDistance(empty, right);
    REQUIRE(dist == 3);
    dist = strutil::levenshteinDistance(left, empty);
    REQUIRE(dist == 2);
}

TEST_CASE("levenshteinDistance (string_view) - both empty", "[Str Util]") {
    const std::string_view empty;
    int dist = strutil::levenshteinDistance(empty, empty);
    REQUIRE(dist == 0);
}

TEST_CASE("levenshteinDistance (string_view) - string too large", "[Str Util]") {
    const std::string tooLongBuffer(strutil::MAX_LEVENSHTEIN_LENGTH + 1, 'A');
    const std::string_view tooLong = tooLongBuffer;
    const std::string_view empty;
    int dist = strutil::levenshteinDistance(tooLong, empty);
    REQUIRE(dist == -1);
    dist = strutil::levenshteinDistance(empty, tooLong);
    REQUIRE(dist == -1);
}

TEST_CASE("levenshteinDistance (string_view) - views into a larger buffer", "[Str Util]") {
    // The reason this overload exists: the views below are not NUL-terminated and do not own
    // their characters, so the distance must come out of length() alone, ignoring everything
    // surrounding them in the buffer. Same operands - and so the same answer - as the basic case.
    const std::string buffer = "xxserge123yy";
    const std::string_view left = std::string_view(buffer).substr(2, 5);
    const std::string_view right = std::string_view(buffer).substr(7, 3);

    REQUIRE(left == "serge");
    REQUIRE(right == "123");
    REQUIRE(strutil::levenshteinDistance(left, right) == 5);
}

TEST_CASE("parseNumber", "[Str Util]") {
    REQUIRE(strutil::parseNumber<int>("34") == 34);
    REQUIRE(strutil::parseNumber<int>("a34") == std::nullopt);
    REQUIRE(strutil::parseNumber<int>("34v") == std::nullopt);
    REQUIRE(strutil::parseNumber<int>("") == std::nullopt);
    REQUIRE(strutil::parseNumber<int>("1,400") == std::nullopt);
    REQUIRE(strutil::parseNumber<double>("1.400") == 1.4);
    REQUIRE(strutil::parseNumber<double>("0.0") == 0.0);
}

TEST_CASE("capitalize", "[Str Util]") {
    std::string dist = strutil::capitalize("serge");
    REQUIRE(dist == "Serge");
}

TEST_CASE("capitalize empty string", "[Str Util]") {
    std::string dist = strutil::capitalize("");
    REQUIRE(dist == "");
}

TEST_CASE("equalsIgnoreCase", "[Str Util]") {
    REQUIRE(strutil::equalsIgnoreCase("Hello", "hello") == true);
    REQUIRE(strutil::equalsIgnoreCase("HELLO", "hello") == true);
    REQUIRE(strutil::equalsIgnoreCase("hello", "world") == false);
    REQUIRE(strutil::equalsIgnoreCase("hello", "hell") == false);
    REQUIRE(strutil::equalsIgnoreCase("", "") == true);
}

TEST_CASE("ltrim", "[Str Util]") {
    std::string leading = "   hello";
    strutil::ltrim(leading);
    REQUIRE(leading == "hello");

    std::string noLeading = "hello   ";
    strutil::ltrim(noLeading);
    REQUIRE(noLeading == "hello   ");

    std::string allSpace = "   ";
    strutil::ltrim(allSpace);
    REQUIRE(allSpace == "");
}

TEST_CASE("rtrim", "[Str Util]") {
    std::string trailing = "hello   ";
    strutil::rtrim(trailing);
    REQUIRE(trailing == "hello");

    std::string noTrailing = "   hello";
    strutil::rtrim(noTrailing);
    REQUIRE(noTrailing == "   hello");

    std::string allSpace = "   ";
    strutil::rtrim(allSpace);
    REQUIRE(allSpace == "");
}

TEST_CASE("trim", "[Str Util]") {
    std::string both = "   hello world   ";
    strutil::trim(both);
    REQUIRE(both == "hello world");

    std::string neither = "hello";
    strutil::trim(neither);
    REQUIRE(neither == "hello");

    std::string allSpace = "     ";
    strutil::trim(allSpace);
    REQUIRE(allSpace == "");
}

TEST_CASE("containsChar", "[Str Util]") {
    REQUIRE(strutil::containsChar("hello", 'e') == true);
    REQUIRE(strutil::containsChar("hello", 'z') == false);
    REQUIRE(strutil::containsChar("", 'a') == false);
}

TEST_CASE("replaceAll", "[Str Util]") {
    std::string s = "the cat sat on the mat";
    strutil::replaceAll(s, "at", "og");
    REQUIRE(s == "the cog sog on the mog");

    std::string none = "hello";
    strutil::replaceAll(none, "z", "y");
    REQUIRE(none == "hello");

    std::string emptyFrom = "hello";
    strutil::replaceAll(emptyFrom, "", "y");
    REQUIRE(emptyFrom == "hello");

    std::string adjacent = "aaaa";
    strutil::replaceAll(adjacent, "aa", "b");
    REQUIRE(adjacent == "bb");
}

TEST_CASE("toLower - mutates in place", "[Str Util]") {
    std::string s = "HeLLo WoRLD";
    strutil::toLowerInPlace(s);
    REQUIRE(s == "hello world");
}

TEST_CASE("toLower - const overload leaves original untouched", "[Str Util]") {
    const std::string s = "HeLLo WoRLD";
    std::string result = strutil::toLower(s);
    REQUIRE(result == "hello world");
    REQUIRE(s == "HeLLo WoRLD");
}
