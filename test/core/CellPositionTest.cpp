#include <limits>
#include <map>
#include <utility>
#include <catch2/catch_test_macros.hpp>
#include "core/CellPosition.h"

using namespace dtp;

TEST_CASE("CellPosition - default constructor", "[CellPosition]") {
    CellPosition c;

    REQUIRE(c.x() == 0);
    REQUIRE(c.y() == 0);
    REQUIRE(c.hash() == CellPosition::generateHash(0, 0));
}

TEST_CASE("CellPosition - x y constructor", "[CellPosition]") {
    const CellPosition c(3, 4);

    REQUIRE(c.x() == 3);
    REQUIRE(c.y() == 4);
    REQUIRE(c.hash() == CellPosition::generateHash(3, 4));
}

TEST_CASE("CellPosition - hash", "[CellPosition]") {
    const CellPosition c1(3, 4);
    const CellPosition c2(4, 3);

    REQUIRE(c1.hash() != c2.hash());
}

TEST_CASE("CellPosition - generateHash is deterministic", "[CellPosition]") {
    REQUIRE(CellPosition::generateHash(3, 4) == CellPosition::generateHash(3, 4));
}

TEST_CASE("CellPosition - generateHash differs on inputs", "[CellPosition]") {
    REQUIRE(CellPosition::generateHash(0, 0) != CellPosition::generateHash(0, 1));
    REQUIRE(CellPosition::generateHash(0, 0) != CellPosition::generateHash(1, 0));
}

TEST_CASE("CellPosition - generateHash is well-behaved at boundary values", "[CellPosition]") {
    constexpr size64 maxVal = std::numeric_limits<size64>::max();

    REQUIRE(CellPosition::generateHash(maxVal, 0) != CellPosition::generateHash(0, maxVal));
    REQUIRE(CellPosition::generateHash(maxVal, maxVal) != CellPosition::generateHash(0, 0));
}

TEST_CASE("CellPosition - copy constructor", "[CellPosition]") {
    const CellPosition c1(3, 4);
    const CellPosition c2(c1);

    REQUIRE(c2.x() == c1.x());
    REQUIRE(c2.y() == c1.y());
    REQUIRE(c2.hash() == c1.hash());
}

TEST_CASE("CellPosition - copy constructor via assignment syntax", "[CellPosition]") {
    const CellPosition c1(3, 4);
    const CellPosition c2 = c1;

    REQUIRE(c1.hash() == c2.hash());
}

TEST_CASE("CellPosition - move constructor", "[CellPosition]") {
    CellPosition c1(3, 4);
    const size64 expectedHash = c1.hash();

    const CellPosition c2(std::move(c1));

    REQUIRE(c2.x() == 3);
    REQUIRE(c2.y() == 4);
    REQUIRE(c2.hash() == expectedHash);
}

TEST_CASE("CellPosition - copy assignment", "[CellPosition]") {
    const CellPosition c1(3, 4);

    CellPosition c2(0, 0);
    c2 = c1;

    REQUIRE(c2.x() == c1.x());
    REQUIRE(c2.y() == c1.y());
    REQUIRE(c1.hash() == c2.hash());
}

TEST_CASE("CellPosition - copy assignment self assignment", "[CellPosition]") {
    CellPosition c1(3, 4);
    const size64 expectedHash = c1.hash();

    c1 = c1;

    REQUIRE(c1.x() == 3);
    REQUIRE(c1.y() == 4);
    REQUIRE(c1.hash() == expectedHash);
}

TEST_CASE("CellPosition - move assignment", "[CellPosition]") {
    CellPosition c1(3, 4);
    const size64 expectedHash = c1.hash();

    CellPosition c2(0, 0);
    c2 = std::move(c1);

    REQUIRE(c2.x() == 3);
    REQUIRE(c2.y() == 4);
    REQUIRE(c2.hash() == expectedHash);
}

TEST_CASE("CellPosition - move assignment self assignment", "[CellPosition]") {
    CellPosition c1(3, 4);
    const size64 expectedHash = c1.hash();

    c1 = std::move(c1);

    REQUIRE(c1.x() == 3);
    REQUIRE(c1.y() == 4);
    REQUIRE(c1.hash() == expectedHash);
}

TEST_CASE("CellPosition - set updates x, y and hash", "[CellPosition]") {
    CellPosition c(3, 4);

    c.set(5, 6);

    REQUIRE(c.x() == 5);
    REQUIRE(c.y() == 6);
    REQUIRE(c.hash() == CellPosition::generateHash(5, 6));
}

TEST_CASE("CellPosition - set with unchanged coordinates leaves hash unchanged", "[CellPosition]") {
    CellPosition c(3, 4);
    const size64 expectedHash = c.hash();

    c.set(3, 4);

    REQUIRE(c.x() == 3);
    REQUIRE(c.y() == 4);
    REQUIRE(c.hash() == expectedHash);
}

TEST_CASE("CellPosition - setX updates x and hash, leaves y unchanged", "[CellPosition]") {
    CellPosition c(3, 4);

    c.setX(9);

    REQUIRE(c.x() == 9);
    REQUIRE(c.y() == 4);
    REQUIRE(c.hash() == CellPosition::generateHash(9, 4));
}

TEST_CASE("CellPosition - setX with unchanged value leaves hash unchanged", "[CellPosition]") {
    CellPosition c(3, 4);
    const size64 expectedHash = c.hash();

    c.setX(3);

    REQUIRE(c.x() == 3);
    REQUIRE(c.hash() == expectedHash);
}

TEST_CASE("CellPosition - setY updates y and hash, leaves x unchanged", "[CellPosition]") {
    CellPosition c(3, 4);

    c.setY(9);

    REQUIRE(c.x() == 3);
    REQUIRE(c.y() == 9);
    REQUIRE(c.hash() == CellPosition::generateHash(3, 9));
}

TEST_CASE("CellPosition - setY with unchanged value leaves hash unchanged", "[CellPosition]") {
    CellPosition c(3, 4);
    const size64 expectedHash = c.hash();

    c.setY(4);

    REQUIRE(c.y() == 4);
    REQUIRE(c.hash() == expectedHash);
}

TEST_CASE("CellPosition - map", "[CellPosition]") {
    std::map<size64, CellPosition> map;
    CellPosition c1(3, 4);
    map[c1.hash()] = c1;

    const CellPosition c2(300, 340);
    map[c2.hash()] = c2;

    REQUIRE(map.count(c1.hash()) == 1);
    REQUIRE(map.count(c2.hash()) == 1);
}

TEST_CASE("CellPosition - map duplicate", "[CellPosition]") {
    std::map<size64, CellPosition> map;
    CellPosition c1(3, 4);
    size64 hash = c1.hash();
    map[hash] = c1;

    CellPosition c2(3, 4);
    map[hash] = c2;

    REQUIRE(map.size() == 1);
    REQUIRE(map.count(hash) == 1);
}

TEST_CASE("CellPosition - map erase", "[CellPosition]") {
    std::map<size64, CellPosition> map;
    CellPosition c1(3, 4);
    map[c1.hash()] = c1;
    const CellPosition c2(900, 4);
    map[c2.hash()] = c2;

    map.erase(c1.hash());
    REQUIRE(map.size() == 1);
    REQUIRE(map.count(c1.hash()) == 0);
    REQUIRE(map.count(c2.hash()) == 1);
}
