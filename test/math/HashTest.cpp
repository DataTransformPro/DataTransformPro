#include <catch2/catch_test_macros.hpp>

#include <filesystem>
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
    const size32 h1 = generateHash("one two three");
    const size32 h2 = generateHash(std::string("one two three"));

    REQUIRE(h1 == h2);
}

TEST_CASE("generate crc32 hash", "[hash]") {
    const size32 crc = crc32(std::string("serge"));
    REQUIRE(crc == 0x34b9beba);

    const size32 crc2 = crc32(std::string("serg"));
    REQUIRE(crc != crc2);

    const size32 crc3 = crc32(std::string("serge "));
    REQUIRE(crc != crc3);
}

TEST_CASE("generate crc32 hash std::filesystem::path", "[hash]") {
    // path is intentionally relative (not REPO_DIR-based) - crc32() hashes the path string itself,
    // so an absolute path would bake the checkout location into the expected hash.
    // generic_string() keeps the '/' separator and narrow chars on every platform.
    const std::filesystem::path path = std::filesystem::path("data") / "mmc2.csv";
    const size32 crc = crc32(path.generic_string());
    REQUIRE(crc == 0x1c598875);
}
