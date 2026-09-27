#include <catch2/catch_test_macros.hpp>

#include "core/Global.h"
#include "math/Hash.h"

using namespace dtp;

TEST_CASE("string", "[generateHash]") {
    std::string s("hello");
    size32 h1 = generateHash(s);
    std::string s2("hello ");
    size32 h2 = generateHash(s2);

    std::string s3(" helLo");
    size32 h3 = generateHash(s3);

    REQUIRE(h1 != h2);
    REQUIRE(h2 != h3);
    REQUIRE(h1 != h3);
}

TEST_CASE("char", "[generateHash]") {
    size32 h1 = generateHash("hello");
    size32 h2 = generateHash("hello ");
    size32 h3 = generateHash(" helLo");

    REQUIRE(h1 != h2);
    REQUIRE(h2 != h3);
    REQUIRE(h1 != h3);
}

TEST_CASE("char should equal string", "[generateHash]") {
    std::string s("one two three");
    size32 h1 = generateHash(s);

    std::string s2("one two three");
    size32 h2 = generateHash(s2);

    REQUIRE(h1 == h2);
}
