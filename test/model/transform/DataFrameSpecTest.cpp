#include <catch2/catch_test_macros.hpp>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "model/transform/DataFrameSpec.h"

using namespace dtp;

namespace {

DataFrameSpec makeSpec() {
    DataFrameSpec spec("dfs-1", "sales");
    spec.appendField(std::make_shared<FieldSpec>("fs-1", "date", dateColumn));
    spec.appendField(std::make_shared<FieldSpec>("fs-2", "price", realColumn));
    spec.appendField(std::make_shared<FieldSpec>("fs-3", "region", categoryColumn));
    return spec;
}

void requireSame(const DataFrameSpec& actual, const DataFrameSpec& expected) {
    REQUIRE(expected.id() == actual.id());
    REQUIRE(expected.name() == actual.name());
    REQUIRE(expected.size() == actual.size());
    for (size32 i = 0; i < expected.size(); ++i) {
        const FieldSpec& e = *expected.getFields()[i];
        const FieldSpec& a = *actual.getFields()[i];
        REQUIRE(e.id() == a.id());
        REQUIRE(e.name() == a.name());
        REQUIRE(e.type() == a.type());
    }
}

}  // namespace

TEST_CASE("DataFrameSpec - constructor generates id", "[DataFrameSpec]") {
    const DataFrameSpec spec("sales");

    REQUIRE(spec.id().starts_with("dfs-"));
    REQUIRE("sales" == spec.name());
    REQUIRE(0 == spec.size());
}

TEST_CASE("DataFrameSpec - appendField adds to end", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    REQUIRE(3 == spec.size());
    REQUIRE("fs-1" == spec.getFields()[0]->id());
    REQUIRE("fs-2" == spec.getFields()[1]->id());
    REQUIRE("fs-3" == spec.getFields()[2]->id());
}

TEST_CASE("DataFrameSpec - insertField at start, middle and end", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();

    spec.insertField(0, std::make_shared<FieldSpec>("fs-a", "a", integerColumn));
    spec.insertField(2, std::make_shared<FieldSpec>("fs-b", "b", integerColumn));
    spec.insertField(spec.size(), std::make_shared<FieldSpec>("fs-c", "c", integerColumn));

    REQUIRE(6 == spec.size());
    REQUIRE("fs-a" == spec.getFields()[0]->id());
    REQUIRE("fs-1" == spec.getFields()[1]->id());
    REQUIRE("fs-b" == spec.getFields()[2]->id());
    REQUIRE("fs-2" == spec.getFields()[3]->id());
    REQUIRE("fs-3" == spec.getFields()[4]->id());
    REQUIRE("fs-c" == spec.getFields()[5]->id());
}

TEST_CASE("DataFrameSpec - removeField by index", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();

    spec.removeField(size32{1});

    REQUIRE(2 == spec.size());
    REQUIRE("fs-1" == spec.getFields()[0]->id());
    REQUIRE("fs-3" == spec.getFields()[1]->id());
}

TEST_CASE("DataFrameSpec - removeField with bad index is no-op", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();
    DataFrameSpec empty("empty");

    spec.removeField(size32{3});
    empty.removeField(size32{0});

    REQUIRE(3 == spec.size());
    REQUIRE(0 == empty.size());
}

TEST_CASE("DataFrameSpec - insertField past end is no-op", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();
    DataFrameSpec empty("empty");

    spec.insertField(4, std::make_shared<FieldSpec>("fs-x", "x", integerColumn));
    empty.insertField(1, std::make_shared<FieldSpec>("fs-x", "x", integerColumn));

    REQUIRE(3 == spec.size());
    REQUIRE(0 == empty.size());
}

TEST_CASE("DataFrameSpec - insertField into empty spec", "[DataFrameSpec]") {
    DataFrameSpec spec("empty");

    spec.insertField(0, std::make_shared<FieldSpec>("fs-x", "x", integerColumn));

    REQUIRE(1 == spec.size());
    REQUIRE("fs-x" == spec.getFields()[0]->id());
}

TEST_CASE("DataFrameSpec - removeField by id", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();

    spec.removeField(Id("fs-1"));

    REQUIRE(2 == spec.size());
    REQUIRE("fs-2" == spec.getFields()[0]->id());
    REQUIRE("fs-3" == spec.getFields()[1]->id());
}

TEST_CASE("DataFrameSpec - removeField with unknown id is no-op", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();

    spec.removeField(Id("missing"));

    REQUIRE(3 == spec.size());
}

TEST_CASE("DataFrameSpec - clearFields", "[DataFrameSpec]") {
    DataFrameSpec spec = makeSpec();

    spec.clearFields();

    REQUIRE(0 == spec.size());
    REQUIRE(spec.getFields().empty());
}

TEST_CASE("DataFrameSpec - getField by index", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    const FieldSpecsPtr field = spec.getField(size32{1});

    REQUIRE("fs-2" == field->id());
    REQUIRE("price" == field->name());
    REQUIRE(realColumn == field->type());
}

TEST_CASE("DataFrameSpec - getField by bad index throws", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    REQUIRE_THROWS_AS(spec.getField(size32{3}), std::out_of_range);
    REQUIRE_THROWS_AS(DataFrameSpec("empty").getField(size32{0}), std::out_of_range);
}

TEST_CASE("DataFrameSpec - getField by id", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    const FieldSpecsPtr field = spec.getField(Id("fs-3"));

    REQUIRE("fs-3" == field->id());
    REQUIRE("region" == field->name());
    REQUIRE(categoryColumn == field->type());
}

TEST_CASE("DataFrameSpec - getField by unknown id throws", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    REQUIRE_THROWS_AS(spec.getField(Id("missing")), std::out_of_range);
}

TEST_CASE("DataFrameSpec - getPosition", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    REQUIRE(0 == spec.getPosition("fs-1"));
    REQUIRE(1 == spec.getPosition("fs-2"));
    REQUIRE(2 == spec.getPosition("fs-3"));
}

TEST_CASE("DataFrameSpec - getPosition with unknown id throws", "[DataFrameSpec]") {
    const DataFrameSpec spec = makeSpec();

    REQUIRE_THROWS_AS(spec.getPosition("missing"), std::out_of_range);
    REQUIRE_THROWS_AS(DataFrameSpec("empty").getPosition("fs-1"), std::out_of_range);
}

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
    REQUIRE(3 == copy.size());
}

TEST_CASE("DataFrameSpec - copy is independent of source", "[DataFrameSpec]") {
    DataFrameSpec original = makeSpec();
    DataFrameSpec copy(original);

    copy.removeField(Id("fs-2"));
    original.clearFields();

    REQUIRE(0 == original.size());
    REQUIRE(2 == copy.size());
    REQUIRE("fs-1" == copy.getFields()[0]->id());
    REQUIRE("fs-3" == copy.getFields()[1]->id());
}

TEST_CASE("DataFrameSpec - copy assignment", "[DataFrameSpec]") {
    const DataFrameSpec original = makeSpec();
    DataFrameSpec target("dfs-2", "other");
    target.appendField(std::make_shared<FieldSpec>("fs-9", "x", integerColumn));

    target = original;

    requireSame(target, original);
    REQUIRE(3 == original.size());  // source unchanged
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
    target.appendField(std::make_shared<FieldSpec>("fs-9", "x", integerColumn));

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
    REQUIRE(copy.getFields().empty());
}

TEST_CASE("DataFrameSpec - vector growth keeps values", "[DataFrameSpec]") {
    std::vector<DataFrameSpec> specs;
    for (size32 i = 0; i < 20; ++i) {
        DataFrameSpec spec("dfs-" + std::to_string(i), "frame" + std::to_string(i));
        spec.appendField(std::make_shared<FieldSpec>("fs-" + std::to_string(i), "field", integerColumn));
        specs.push_back(std::move(spec));
    }

    for (size32 i = 0; i < 20; ++i) {
        REQUIRE("dfs-" + std::to_string(i) == specs[i].id());
        REQUIRE("frame" + std::to_string(i) == specs[i].name());
        REQUIRE(1 == specs[i].size());
        REQUIRE("fs-" + std::to_string(i) == specs[i].getFields()[0]->id());
    }
}
