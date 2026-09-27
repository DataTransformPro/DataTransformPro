#include <catch2/catch_test_macros.hpp>
#include "catch2/matchers/catch_matchers.hpp"
#include <QtTest/qtestcase.h>

#include "model/dataframe/Category.h"

#include "model/convert/CategoryColumnConverter.h"

using namespace dtp;

TEST_CASE("Category - basic", "[Category]") {
    Category animal("animal");

    animal.addLabel("dog");
    animal.addLabel("dog");
    animal.addLabel("cat");
    animal.addLabel("fish");
    animal.addLabel("goat");

    REQUIRE(animal.size() == 4);

    REQUIRE(animal.getIndex("dog") == 1);
    REQUIRE(animal.getIndex("cat") == 2);
    REQUIRE(animal.getIndex("fish") == 3);
    REQUIRE(animal.getIndex("goat") == 4);

    REQUIRE(animal.getLabel(1) == "dog");
    REQUIRE(animal.getLabel(2) == "cat");
    REQUIRE(animal.getLabel(3) == "fish");
    REQUIRE(animal.getLabel(4) == "goat");
}

TEST_CASE("Category - not-found lookups", "[Category]") {
    Category animal("animal");

    animal.addLabel("dog");

    REQUIRE(animal.getLabel(999) == "");
    REQUIRE(animal.getIndex("nonexistent") == Category::EMPTY_INDEX);
}

TEST_CASE("Category - name accessor", "[Category]") {
    const Category animal("animal");

    REQUIRE(animal.name() == "animal");
}

TEST_CASE("TransparentStringHash - matches std::hash<std::string_view>", "[Category]") {
    const TransparentStringHash hasher;
    const std::string_view sv = "dog";

    REQUIRE(hasher(sv) == std::hash<std::string_view>{}(sv));

    // hash must be computable from a std::string too (heterogeneous lookup requires this to
    // agree with the string_view hash for equal content)
    const std::string s = "dog";
    REQUIRE(hasher(s) == std::hash<std::string_view>{}(std::string_view(s)));
}

TEST_CASE("Category - _labelMap lookup via string_view avoids building a std::string", "[Category]") {
    Category animal("animal");

    animal.addLabel("dog");
    animal.addLabel("cat");

    // carve string_views out of a buffer that is not, itself, one of the stored keys - if
    // TransparentStringHash/std::equal_to<> heterogeneous lookup on _labelMap were broken (e.g.
    // reverting to a plain std::unordered_map<std::string, size32, TransparentStringHash>, which
    // silently disables transparent lookup because equal_to<std::string> is not transparent),
    // this would fail to compile or fail to find the label.
    const std::string buffer = "dog,cat,fish";
    const std::string_view dogView(buffer.data(), 3);
    const std::string_view catView(buffer.data() + 4, 3);

    REQUIRE(dogView == "dog");
    REQUIRE(catView == "cat");

    REQUIRE(animal.getIndex(dogView) == animal.getIndex("dog"));
    REQUIRE(animal.getIndex(catView) == animal.getIndex("cat"));

    // addLabel on an existing label, addressed only via a transient view, must not add a
    // duplicate entry
    animal.addLabel(dogView);
    REQUIRE(animal.size() == 2);
}

TEST_CASE("Category - label lookup distinguishes labels differing only past the view length", "[Category]") {
    Category animal("animal");

    animal.addLabel("dog");
    animal.addLabel("doghouse");

    REQUIRE(animal.size() == 2);

    const std::string buffer = "doghouse";
    const std::string_view shortView(buffer.data(), 3);  // "dog", not "doghouse"

    REQUIRE(animal.getIndex(shortView) == animal.getIndex("dog"));
    REQUIRE(animal.getIndex(shortView) != animal.getIndex("doghouse"));
}
