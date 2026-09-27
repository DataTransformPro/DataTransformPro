#include <iostream>
#include <catch2/catch_test_macros.hpp>
#include "core/Id.h"

using namespace dtp;

TEST_CASE("generate id", "[Id]") {
    Id id = generateId("g");
    Id id2 = generateId("g");
    Id id3 = generateId("g");
    REQUIRE(id != id2);
    REQUIRE(id2 != id3);
}

TEST_CASE("generate id with valid prefix has prefix-number form", "[Id]") {
    Id id = generateId("g");

    REQUIRE(id.starts_with("g-"));
    REQUIRE(id.size() > std::string("g-").size());
}

// nullptr prefix must not crash (short-circuited before dereferencing) and falls back to a
// plain numeric id, same as an empty-string prefix
TEST_CASE("generate id with nullptr prefix does not crash", "[Id]") {
    Id id = generateId(nullptr);

    REQUIRE(id.empty() == false);
    REQUIRE(id.find('-') == std::string::npos);
}

TEST_CASE("generate id with empty string prefix falls back to plain numeric id", "[Id]") {
    Id id = generateId("");

    REQUIRE(id.empty() == false);
    REQUIRE(id.find('-') == std::string::npos);
}

TEST_CASE("generate id with nullptr and empty prefix are still unique across calls", "[Id]") {
    Id id1 = generateId(nullptr);
    Id id2 = generateId(nullptr);
    Id id3 = generateId("");

    REQUIRE(id1 != id2);
    REQUIRE(id2 != id3);
}

TEST_CASE("generate id is deterministic for a given randseed", "[Id]") {
    Id id1 = generateId("g", 12345);
    Id id2 = generateId("g", 12345);

    REQUIRE(id1 == id2);
}

TEST_CASE("generateSimpleId is deterministic for the same input", "[Id]") {
    size32 hash1 = generateSimpleId("some-value");
    size32 hash2 = generateSimpleId("some-value");

    REQUIRE(hash1 == hash2);
}

TEST_CASE("generateSimpleId differs for different inputs", "[Id]") {
    size32 hash1 = generateSimpleId("some-value");
    size32 hash2 = generateSimpleId("some-other-value");

    REQUIRE(hash1 != hash2);
}
