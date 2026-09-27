#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/Tokenizer.h"

using namespace dtp;

TEST_CASE("parseCSVLine - simple comma separated fields", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("a,b,c", ',');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1] == "b");
    REQUIRE(result[2] == "c");
}

TEST_CASE("parseCSVLine - empty field in the middle", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("a,,c", ',');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1].empty());
    REQUIRE(result[2] == "c");
}

TEST_CASE("parseCSVLine - trailing empty field", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("a,b,", ',');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1] == "b");
    REQUIRE(result[2].empty());
}

TEST_CASE("parseCSVLine - leading empty field", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine(",a", ',');
    REQUIRE(result.size() == 2);
    REQUIRE(result[0].empty());
    REQUIRE(result[1] == "a");
}

TEST_CASE("parseCSVLine - single field, no delimiter present", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("hello", ',');
    REQUIRE(result.size() == 1);
    REQUIRE(result[0] == "hello");
}

TEST_CASE("parseCSVLine - empty line yields one empty field", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("", ',');
    REQUIRE(result.size() == 1);
    REQUIRE(result[0].empty());
}

TEST_CASE("parseCSVLine - quoted field strips the surrounding quotes", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine(R"("hello")", ',');
    REQUIRE(result.size() == 1);
    REQUIRE(result[0] == "hello");
}

TEST_CASE("parseCSVLine - delimiter inside quotes is not a field separator", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine(R"(a,"b,c",d)", ',');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1] == "b,c");
    REQUIRE(result[2] == "d");
}

TEST_CASE("parseCSVLine - respects a non-comma delimiter", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine("a\tb\tc", '\t');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1] == "b");
    REQUIRE(result[2] == "c");
}

// Documents current behaviour rather than strict CSV-escaping semantics: every '"' is a
// bare inQuotes toggle, so a doubled "" (the standard CSV escape for a literal quote)
// collapses to nothing instead of producing a literal quote character in the field.
TEST_CASE("parseCSVLine - doubled quotes collapse rather than escape to a literal quote", "[Tokenizer]") {
    std::vector<std::string> result = parseCSVLine(R"(a,"b""c",d)", ',');
    REQUIRE(result.size() == 3);
    REQUIRE(result[0] == "a");
    REQUIRE(result[1] == "bc");
    REQUIRE(result[2] == "d");
}
