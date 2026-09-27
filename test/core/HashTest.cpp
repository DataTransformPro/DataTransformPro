#include <catch2/catch_test_macros.hpp>

#include "math/Hash.h"
#include <filesystem>

using namespace dtp;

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
    const std::filesystem::path path = std::filesystem::path("data") / "mmc2.csv";
    const size32 crc = crc32(path.c_str());
    REQUIRE(crc == 0x1c598875);
}
