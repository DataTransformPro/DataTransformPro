#include <catch2/catch_test_macros.hpp>

#include <string>

#include "model/dataframe/MemoryMap.h"

using namespace dtp;

// Regression tests for needsCsvQuoting's fixed heuristic (MemoryMap.cpp:16-24). It used to
// treat any field whose *content* merely started and ended with '"' as already CSV-quoted and
// leave it untouched - so a field whose actual data was, say, the 7-character string `"hello"`
// (quotes as data, not CSV syntax) would round-trip through save/reload as the quoted field
// `hello`, silently dropping the quote characters. Quoting must depend only on whether the
// content contains a character RFC 4180 requires escaping, never on where a '"' happens to sit.

TEST_CASE("serializeFieldStd leaves a plain field untouched", "[MemoryMap][csv-quoting]") {
    std::string value = "hello";
    serializeFieldStd(value);
    REQUIRE(value == "hello");
}

TEST_CASE("serializeFieldStd leaves an empty field untouched", "[MemoryMap][csv-quoting]") {
    std::string value;
    serializeFieldStd(value);
    REQUIRE(value.empty());
}

TEST_CASE("serializeFieldStd quotes a field containing a comma", "[MemoryMap][csv-quoting]") {
    std::string value = "a,b";
    serializeFieldStd(value);
    REQUIRE(value == "\"a,b\"");
}

TEST_CASE("serializeFieldStd quotes a field containing a newline", "[MemoryMap][csv-quoting]") {
    std::string value = "a\nb";
    serializeFieldStd(value);
    REQUIRE(value == "\"a\nb\"");
}

TEST_CASE("serializeFieldStd quotes a field containing a carriage return", "[MemoryMap][csv-quoting]") {
    std::string value = "a\rb";
    serializeFieldStd(value);
    REQUIRE(value == "\"a\rb\"");
}

TEST_CASE("serializeFieldStd escapes a field whose data starts and ends with a quote", "[MemoryMap][csv-quoting]") {
    // The literal 7-character data value: "hello" (quotes are part of the data itself).
    std::string value = "\"hello\"";
    serializeFieldStd(value);
    // Correct RFC 4180 encoding doubles every embedded quote and wraps the whole field.
    REQUIRE(value == "\"\"\"hello\"\"\"");
}

TEST_CASE("serializeFieldStd escapes a field that is a single quote character", "[MemoryMap][csv-quoting]") {
    std::string value = "\"";
    serializeFieldStd(value);
    REQUIRE(value == "\"\"\"\"");
}

TEST_CASE("serializeFieldStd escapes a quote embedded mid-field", "[MemoryMap][csv-quoting]") {
    std::string value = "say \"hi\" now";
    serializeFieldStd(value);
    REQUIRE(value == "\"say \"\"hi\"\" now\"");
}
