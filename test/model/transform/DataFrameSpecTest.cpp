#include <catch2/catch_test_macros.hpp>
#include <type_traits>
#include <utility>
#include <vector>

#include "model/transform/DataFrameSpec.h"

using namespace dtp;

namespace {

DataFrameSpec makeSpec() {
    DataFrameSpec spec("dfs-1", "sales");
    spec.appendField(FieldSpec("fs-1", "date", 0, dateColumn));
    spec.appendField(FieldSpec("fs-2", "price", 1, realColumn));
    spec.appendField(FieldSpec("fs-3", "region", 2, categoryColumn));
    return spec;
}

void requireSame(const DataFrameSpec& actual, const DataFrameSpec& expected) {
    REQUIRE(expected.id() == actual.id());
    REQUIRE(expected.name() == actual.name());
    REQUIRE(expected.fields().size() == actual.fields().size());
    for (size_t i = 0; i < expected.fields().size(); ++i) {
        const FieldSpec& e = expected.fields()[i];
        const FieldSpec& a = actual.fields()[i];
        REQUIRE(e.id() == a.id());
        REQUIRE(e.name() == a.name());
        REQUIRE(e.index() == a.index());
        REQUIRE(e.type() == a.type());
    }
}

}  // namespace

TEST_CASE("DataFrameSpec - special members are noexcept movable", "[DataFrameSpec]") {
    REQUIRE(std::is_copy_constructible_v<DataFrameSpec>);
    REQUIRE(std::is_copy_assignable_v<DataFrameSpec>);
    REQUIRE(std::is_nothrow_move_constructible_v<DataFrameSpec>);
    REQUIRE(std::is_nothrow_move_assignable_v<DataFrameSpec>);
}

TEST_CASE("DataFrameSpec - copy constructor", "[DataFrameSpec]") {
    const DataFrameSpec original = makeSpec();
    const DataFrameSpec copy(original);

    requireSame(copy, original);
    REQUIRE(3 == copy.fields().size());
}

TEST_CASE("DataFrameSpec - copy is independent of source", "[DataFrameSpec]") {
    DataFrameSpec original = makeSpec();
    DataFrameSpec copy(original);

    copy.removeField(Id("fs-2"));
    original.clearFields();

    REQUIRE(0 == original.fields().size());
    REQUIRE(2 == copy.fields().size());
    REQUIRE("fs-1" == copy.fields()[0].id());
    REQUIRE("fs-3" == copy.fields()[1].id());
}

TEST_CASE("DataFrameSpec - copy assignment", "[DataFrameSpec]") {
    const DataFrameSpec original = makeSpec();
    DataFrameSpec target("dfs-2", "other");
    target.appendField(FieldSpec("fs-9", "x", 0, integerColumn));

    target = original;

    requireSame(target, original);
    REQUIRE(3 == original.fields().size());  // source unchanged
}

TEST_CASE("DataFrameSpec - copy self-assignment", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();
    const DataFrameSpec expected(spec);
    const DataFrameSpec& alias = spec;

    spec = alias;

    requireSame(spec, expected);
}

TEST_CASE("DataFrameSpec - move constructor", "[DataFrameSpec]") {
    DataFrameSpec original = makeSpec();
    const DataFrameSpec expected(original);

    const DataFrameSpec moved(std::move(original));

    requireSame(moved, expected);
}

TEST_CASE("DataFrameSpec - move assignment", "[DataFrameSpec]") {
    DataFrameSpec original = makeSpec();
    const DataFrameSpec expected(original);
    DataFrameSpec target("dfs-2", "other");
    target.appendField(FieldSpec("fs-9", "x", 0, integerColumn));

    target = std::move(original);

    requireSame(target, expected);
}

TEST_CASE("DataFrameSpec - move self-assignment", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();
    const DataFrameSpec expected(spec);
    DataFrameSpec& alias = spec;

    spec = std::move(alias);

    requireSame(spec, expected);
}

TEST_CASE("DataFrameSpec - copy of empty spec", "[DataFrameSpec]") {
    const DataFrameSpec original("sales");
    const DataFrameSpec copy(original);

    REQUIRE_FALSE(original.id().empty());
    REQUIRE(original.id() == copy.id());
    REQUIRE(copy.fields().empty());
}

TEST_CASE("DataFrameSpec - vector growth keeps values", "[DataFrameSpec]") {
    std::vector<DataFrameSpec> specs;
    for (size32 i = 0; i < 20; ++i) {
        DataFrameSpec spec("dfs-" + std::to_string(i), "frame" + std::to_string(i));
        spec.appendField(FieldSpec("fs-" + std::to_string(i), "field", 0, integerColumn));
        specs.push_back(std::move(spec));
    }

    for (size32 i = 0; i < 20; ++i) {
        REQUIRE("dfs-" + std::to_string(i) == specs[i].id());
        REQUIRE("frame" + std::to_string(i) == specs[i].name());
        REQUIRE(1 == specs[i].fields().size());
        REQUIRE("fs-" + std::to_string(i) == specs[i].fields()[0].id());
    }
}
