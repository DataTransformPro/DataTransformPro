#include <catch2/catch_test_macros.hpp>

#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "math/CountedItem.h"

using namespace dtp;

TEST_CASE("CountedItem default constructor leaves count unset", "[CountedItem]") {
    const StringCount item;

    REQUIRE(item.value == std::string_view{});
    REQUIRE(item.count.has_value() == false);
}

TEST_CASE("CountedItem value constructor sets both fields", "[CountedItem]") {
    const StringCount item("apple", 3);

    REQUIRE(item.value == "apple");
    REQUIRE(item.count.has_value());
    REQUIRE(item.count.value() == 3);
}

TEST_CASE("CountedItem ordering compares by count first", "[CountedItem]") {
    const StringCount low("zzz", 1);
    const StringCount high("aaa", 2);

    REQUIRE(low < high);
    REQUIRE(high > low);
}

TEST_CASE("CountedItem ordering breaks ties by value", "[CountedItem]") {
    const StringCount a("aaa", 5);
    const StringCount b("zzz", 5);

    REQUIRE(a < b);
    REQUIRE(b > a);
    REQUIRE_FALSE(b < a);
    REQUIRE_FALSE(a > b);
}

TEST_CASE("CountedItem ordering with unset counts is deterministic", "[CountedItem]") {
    // std::optional compares nullopt as less than any set value, regardless of the underlying type
    const StringCount unset;
    const StringCount set("value", 0);

    REQUIRE(unset < set);
    REQUIRE_FALSE(set < unset);
}

// NOTE: toString() is only exercised here with T = std::string and T = int. It is NOT called
// with T = std::string_view (i.e. on StringCount/StringPercentage, the typedefs actually used
// in src/) because it does not compile for that case: the `if constexpr` only special-cases
// std::string, so std::string_view falls into the std::to_string(value) branch, which has no
// overload for string_view. This is a latent bug in CountedItem.h, currently unreachable because
// nothing in src/ calls toString() on StringCount/StringPercentage - flagged rather than fixed
// here, since fixing it is a production-code change outside the scope of adding tests.
TEST_CASE("CountedItem toString formats a std::string value", "[CountedItem]") {
    const CountedItem<std::string> item("apple", 3u);

    REQUIRE(item.toString() == "apple (3)");
}

TEST_CASE("CountedItem toString shows a placeholder for an unset count", "[CountedItem]") {
    const CountedItem<std::string> item;

    REQUIRE(item.toString() == " (?)");
}

TEST_CASE("CountedItem toString formats a numeric value", "[CountedItem]") {
    const CountedItem<int> item(42, 7);

    REQUIRE(item.toString() == "42 (7)");
}

TEST_CASE("StringPercentage uses a double count", "[CountedItem]") {
    const StringPercentage item("apple", 0.25);

    REQUIRE(item.value == "apple");
    REQUIRE(item.count.value() == 0.25);
}

TEST_CASE("CountedItem instances can be sorted in a std::set", "[CountedItem]") {
    std::set<StringCount> items;
    items.insert(StringCount("banana", 2));
    items.insert(StringCount("apple", 5));
    items.insert(StringCount("cherry", 1));

    std::vector<std::string_view> ordered;
    for (const auto& item : items) ordered.push_back(item.value);

    // std::set<T> orders by operator< (ascending count, ties by value)
    REQUIRE(ordered == std::vector<std::string_view>{"cherry", "banana", "apple"});
}

// rule of zero: a user-declared destructor would silently drop the implicit move members
TEST_CASE("CountedItem is nothrow movable", "[CountedItem]") {
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<CountedItem<std::string>>);
    STATIC_REQUIRE(std::is_nothrow_move_assignable_v<CountedItem<std::string>>);
    STATIC_REQUIRE(std::is_copy_constructible_v<CountedItem<std::string>>);
    STATIC_REQUIRE(std::is_copy_assignable_v<CountedItem<std::string>>);

    CountedItem<std::string> source(std::string(64, 'x'), 3);  // long enough to avoid SSO
    const char* buffer = source.value.data();
    CountedItem<std::string> moved(std::move(source));
    REQUIRE(moved.value.data() == buffer);  // heap buffer was stolen, not copied
    REQUIRE(moved.count == 3u);
}
