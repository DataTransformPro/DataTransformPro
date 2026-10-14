#ifndef DTP_STATISTICITEM_H
#define DTP_STATISTICITEM_H
#include "core/Global.h"
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>

namespace dtp {

template <typename T, typename C = size32>
struct CountedItem {
    T value;
    // std::optional rather than a sentinel value: with the default C = size32 (unsigned), a
    // sentinel like -1 silently wraps to UINT_MAX instead of being a recognizable "unset" marker
    std::optional<C> count;

    CountedItem() : value{}, count(std::nullopt) {
    }

    CountedItem(T val, C n) : value(std::move(val)), count(n) {
    }

    // no user-declared destructor or copy/move members (rule of zero) - declaring any of them
    // suppresses the implicit move, so CountedItem<std::string> would copy on vector growth/sort

    // ties broken by value so ordering is deterministic regardless of the
    // unordered_map iteration order callers build these from
    bool operator<(const CountedItem& other) const {
        if (count != other.count) return count < other.count;
        return value < other.value;
    }

    bool operator>(const CountedItem& other) const {
        if (count != other.count) return count > other.count;
        return value > other.value;
    }

    std::string toString() const {
        const std::string countStr = count.has_value() ? std::to_string(*count) : "?";
        if constexpr (std::is_convertible_v<T, std::string_view>) {
            return std::string(value) + " (" + countStr + ")";
        } else {
            return std::to_string(value) + " (" + countStr + ")";
        }
    }
};

typedef CountedItem<std::string_view, size32> StringCount;
typedef CountedItem<std::string_view, double> StringPercentage;

}  // namespace dtp

#endif
