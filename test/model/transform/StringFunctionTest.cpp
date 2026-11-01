#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

#include "model/transform/StringFunction.h"

using namespace dtp;

TEST_CASE("StringFunction - concatenate, append, prepend", "[StringFunction]") {
    REQUIRE("abcdef" == concatenate("abc", "def"));
    REQUIRE("abc" == concatenate("abc", ""));
    REQUIRE("abc" == concatenate("", "abc"));
    REQUIRE("file.csv" == append("file", ".csv"));
    REQUIRE("pre_file" == prepend("file", "pre_"));
    REQUIRE("" == append("", ""));
}

TEST_CASE("StringFunction - stripChar", "[StringFunction]") {
    REQUIRE("1000000" == stripChar("1,000,000", ","));
    REQUIRE("abc" == stripChar("abc", "x"));
    REQUIRE("" == stripChar("xxx", "x"));
    REQUIRE("" == stripChar("", "x"));
    REQUIRE("abc" == stripChar("abc", ""));
    REQUIRE("Abc" == stripChar("Abc", "a"));  // case sensitive
    REQUIRE("ab" == stripChar("a\r\nb\r\n", "\r\n"));
}

// literals below are UTF-8 (source encoding); byte escapes show the encoding where it matters
TEST_CASE("StringFunction - stripChar UTF-8", "[StringFunction]") {
    SECTION("ASCII removed from UTF-8 input leaves multi-byte characters intact") {
        REQUIRE("caféšmrž" == stripChar("café,šmr,ž", ","));
        REQUIRE("日本語" == stripChar("日 本 語", " "));
    }
    SECTION("two-byte character") {
        REQUIRE("caf" == stripChar("café", "é"));
        REQUIRE("caf" == stripChar("caf\xC3\xA9", "\xC3\xA9"));
        REQUIRE("ab" == stripChar("éaébé", "é"));
    }
    SECTION("three-byte and four-byte characters") {
        REQUIRE("1000" == stripChar("€1000€", "€"));
        REQUIRE("hi" == stripChar("h😀i😀", "😀"));
    }
    SECTION("only the exact character is removed, not others sharing a lead byte") {
        // é = C3 A9 and à = C3 A0 share the lead byte C3
        REQUIRE("à" == stripChar("éàé", "é"));
        REQUIRE("\xC3\xA0" == stripChar("\xC3\xA9\xC3\xA0", "\xC3\xA9"));
    }
    SECTION("result length counts bytes") {
        REQUIRE(5u == length(stripChar("€1,0", ",")));  // € is 3 bytes
    }
}

TEST_CASE("StringFunction - replace", "[StringFunction]") {
    SECTION("case sensitive, all") {
        REQUIRE("a-b-c" == replace("a,b,c", ",", "-"));
        REQUIRE("Cat cat" == replace("Cat dog", "dog", "cat"));
        REQUIRE("Dog dog" == replace("Dog dog", "DOG", "cat"));
    }
    SECTION("case sensitive, first only") {
        REQUIRE("a-b,c" == replace("a,b,c", ",", "-", true, false));
    }
    SECTION("case insensitive keeps unmatched text as is") {
        REQUIRE("cat cat X" == replace("Dog dOG X", "dog", "cat", false));
        REQUIRE("cat dOG X" == replace("Dog dOG X", "dog", "cat", false, false));
    }
    SECTION("edge cases") {
        REQUIRE("abc" == replace("abc", "", "x"));
        REQUIRE("ac" == replace("abc", "b", ""));
        REQUIRE("" == replace("", "a", "b"));
        REQUIRE("bbbb" == replace("aa", "a", "bb"));  // replacement containing match does not loop
    }
}

TEST_CASE("StringFunction - substring", "[StringFunction]") {
    REQUIRE("bcd" == substring("abcdef", 1, 4));
    REQUIRE("abcdef" == substring("abcdef", 0, 6));
    REQUIRE("def" == substring("abcdef", 3, 100));
    REQUIRE("" == substring("abcdef", 6, 10));
    REQUIRE("" == substring("abcdef", 4, 4));
    REQUIRE("" == substring("abcdef", 4, 2));
    REQUIRE("" == substring("", 0, 1));
}

TEST_CASE("StringFunction - case conversion", "[StringFunction]") {
    REQUIRE("HELLO, WORLD 1" == uppercase("Hello, World 1"));
    REQUIRE("hello, world 1" == lowercase("Hello, WORLD 1"));
    REQUIRE("Hello world" == capitalize("hello world"));
    REQUIRE("1abc" == capitalize("1abc"));
    REQUIRE("" == uppercase(""));
    REQUIRE("" == capitalize(""));
}

TEST_CASE("StringFunction - length and isEmpty", "[StringFunction]") {
    REQUIRE(0u == length(""));
    REQUIRE(5u == length("hello"));
    REQUIRE(isEmpty(""));
    REQUIRE_FALSE(isEmpty(" "));
}

TEST_CASE("StringFunction - trim", "[StringFunction]") {
    REQUIRE("abc  " == trimFront(" \t abc  "));
    REQUIRE(" \t abc" == trimBack(" \t abc  \n"));
    REQUIRE("a b" == trim("  a b \r\n"));
    REQUIRE("" == trim("   "));
    REQUIRE("" == trim(""));
}

TEST_CASE("StringFunction - toInteger", "[StringFunction]") {
    SECTION("valid") {
        REQUIRE(42 == toInteger("42"));
        REQUIRE(-42 == toInteger("-42"));
        REQUIRE(42 == toInteger("+42"));
        REQUIRE(0 == toInteger("0"));
        REQUIRE(std::numeric_limits<int>::max() == toInteger("2147483647"));
        REQUIRE(std::numeric_limits<int>::min() == toInteger("-2147483648"));
    }
    SECTION("invalid") {
        REQUIRE_THROWS_AS(toInteger(""), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger("abc"), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger("12abc"), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger("1.5"), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger(" 12"), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger("+-1"), std::invalid_argument);
        REQUIRE_THROWS_AS(toInteger("+"), std::invalid_argument);
    }
    SECTION("out of range") {
        REQUIRE_THROWS_AS(toInteger("2147483648"), std::out_of_range);
        REQUIRE_THROWS_AS(toInteger("-2147483649"), std::out_of_range);
    }
}

TEST_CASE("StringFunction - toReal", "[StringFunction]") {
    SECTION("valid") {
        REQUIRE(1.5 == toReal("1.5"));
        REQUIRE(-1.5 == toReal("-1.5"));
        REQUIRE(1.5 == toReal("+1.5"));
        REQUIRE(42.0 == toReal("42"));
        REQUIRE(1500.0 == toReal("1.5e3"));
        REQUIRE(std::isnan(toReal("nan")));
        REQUIRE(std::isinf(toReal("inf")));
    }
    SECTION("invalid") {
        REQUIRE_THROWS_AS(toReal(""), std::invalid_argument);
        REQUIRE_THROWS_AS(toReal("abc"), std::invalid_argument);
        REQUIRE_THROWS_AS(toReal("1.5x"), std::invalid_argument);
        REQUIRE_THROWS_AS(toReal("1,5"), std::invalid_argument);
        REQUIRE_THROWS_AS(toReal("+-1.5"), std::invalid_argument);
    }
    SECTION("out of range") {
        REQUIRE_THROWS_AS(toReal("1e999"), std::out_of_range);
    }
}

TEST_CASE("StringFunction - toBool", "[StringFunction]") {
    for (const char* text : {"true", "TRUE", "True", "t", "T", "yes", "YES", "y", "1"}) {
        INFO(text);
        REQUIRE(toBool(text));
    }
    for (const char* text : {"false", "FALSE", "f", "no", "No", "n", "N", "0"}) {
        INFO(text);
        REQUIRE_FALSE(toBool(text));
    }
    REQUIRE_THROWS_AS(toBool(""), std::invalid_argument);
    REQUIRE_THROWS_AS(toBool("maybe"), std::invalid_argument);
    REQUIRE_THROWS_AS(toBool(" true"), std::invalid_argument);
    REQUIRE_THROWS_AS(toBool("2"), std::invalid_argument);
}
