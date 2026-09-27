#include <catch2/catch_test_macros.hpp>

#include "core/ContainerHelper.h"

using namespace dtp;

TEST_CASE("setContains", "[ContainerHelper]") {
    std::set<int> s = {1, 2, 3};
    REQUIRE(setContains(s, 2) == true);
    REQUIRE(setContains(s, 4) == false);

    std::set<int> empty;
    REQUIRE(setContains(empty, 1) == false);
}

TEST_CASE("vectorContains", "[ContainerHelper]") {
    std::vector<int> v = {1, 2, 3};
    REQUIRE(vectorContains(v, 2) == true);
    REQUIRE(vectorContains(v, 4) == false);

    std::vector<int> empty;
    REQUIRE(vectorContains(empty, 1) == false);
}

TEST_CASE("dtp::addUnique - appends a new value", "[ContainerHelper]") {
    std::vector<int> v = {1, 2};
    dtp::addUnique(v, 3);
    REQUIRE(v.size() == 3);
    REQUIRE(v.back() == 3);
}

TEST_CASE("dtp::addUnique - does not duplicate an existing value", "[ContainerHelper]") {
    std::vector<int> v = {1, 2, 3};
    dtp::addUnique(v, 2);
    REQUIRE(v.size() == 3);
}

TEST_CASE("dtp::addUnique - on an empty vector", "[ContainerHelper]") {
    std::vector<int> v;
    dtp::addUnique(v, 1);
    REQUIRE(v.size() == 1);
    REQUIRE(v.front() == 1);
}
