#include <catch2/catch_test_macros.hpp>
#include <type_traits>
#include <utility>
#include <vector>

#include "model/transform/FieldSpec.h"

using namespace dtp;

namespace {

void requireSame(const FieldSpec& actual, const FieldSpec& expected) {
    REQUIRE(expected.id() == actual.id());
    REQUIRE(expected.name() == actual.name());
    REQUIRE(expected.index() == actual.index());
    REQUIRE(expected.type() == actual.type());
}

}  // namespace

TEST_CASE("FieldSpec - special members are noexcept movable", "[FieldSpec]") {
    REQUIRE(std::is_copy_constructible_v<FieldSpec>);
    REQUIRE(std::is_copy_assignable_v<FieldSpec>);
    REQUIRE(std::is_nothrow_move_constructible_v<FieldSpec>);
    REQUIRE(std::is_nothrow_move_assignable_v<FieldSpec>);
}

TEST_CASE("FieldSpec - copy constructor", "[FieldSpec]") {
    const FieldSpec original("fs-1", "price", 3, realColumn);
    const FieldSpec copy(original);

    requireSame(copy, original);
    REQUIRE("fs-1" == copy.id());
}

TEST_CASE("FieldSpec - copy assignment", "[FieldSpec]") {
    const FieldSpec original("fs-1", "price", 3, realColumn);
    FieldSpec target("fs-2", "name", 0, characterColumn);

    target = original;

    requireSame(target, original);
    REQUIRE("price" == original.name());  // source unchanged
}

TEST_CASE("FieldSpec - copy self-assignment", "[FieldSpec]") {
    FieldSpec spec("fs-1", "price", 3, realColumn);
    const FieldSpec& alias = spec;

    spec = alias;

    REQUIRE("fs-1" == spec.id());
    REQUIRE("price" == spec.name());
    REQUIRE(3 == spec.index());
    REQUIRE(realColumn == spec.type());
}

TEST_CASE("FieldSpec - move constructor", "[FieldSpec]") {
    FieldSpec original("fs-1", "price", 3, realColumn);
    const FieldSpec expected(original);

    const FieldSpec moved(std::move(original));

    requireSame(moved, expected);
}

TEST_CASE("FieldSpec - move assignment", "[FieldSpec]") {
    FieldSpec original("fs-1", "price", 3, realColumn);
    const FieldSpec expected(original);
    FieldSpec target("fs-2", "name", 0, characterColumn);

    target = std::move(original);

    requireSame(target, expected);
}

TEST_CASE("FieldSpec - move self-assignment", "[FieldSpec]") {
    FieldSpec spec("fs-1", "price", 3, realColumn);
    FieldSpec& alias = spec;

    spec = std::move(alias);

    REQUIRE("fs-1" == spec.id());
    REQUIRE("price" == spec.name());
    REQUIRE(3 == spec.index());
    REQUIRE(realColumn == spec.type());
}

TEST_CASE("FieldSpec - generated id is kept by copy", "[FieldSpec]") {
    const FieldSpec original("price", 3, realColumn);
    const FieldSpec copy(original);

    REQUIRE_FALSE(original.id().empty());
    REQUIRE(original.id() == copy.id());
}

TEST_CASE("FieldSpec - vector growth keeps values", "[FieldSpec]") {
    std::vector<FieldSpec> specs;
    for (size32 i = 0; i < 20; ++i) {
        specs.emplace_back("fs-" + std::to_string(i), "field" + std::to_string(i), i, integerColumn);
    }

    for (size32 i = 0; i < 20; ++i) {
        REQUIRE("fs-" + std::to_string(i) == specs[i].id());
        REQUIRE("field" + std::to_string(i) == specs[i].name());
        REQUIRE(i == specs[i].index());
    }
}
