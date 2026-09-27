#ifndef DTP_CATEGORY_H
#define DTP_CATEGORY_H
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

#include "core/Global.h"

namespace dtp {

// lets the label map be searched with a std::string_view without building a std::string
struct TransparentStringHash {
    using is_transparent = void;

    size_t operator()(std::string_view s) const {
        return std::hash<std::string_view>{}(s);
    }
};

/**
 * Models categorical variables
 * indices are 1-based, 0 means empty
 * supports 2^32 categories
 */
class Category {
    std::string _name;
    std::unordered_map<size32, std::string> _indexMap;  // internal index -> label
    std::unordered_map<std::string, size32, TransparentStringHash, std::equal_to<>> _labelMap;  // label -> internal index
    size32 _count = 0;

   public:
    explicit Category(const std::string& name);
    ~Category() = default;

    const std::string& name() const;

    // returns the label's index, adding the label first if it is new
    size32 addLabel(std::string_view label);

    // return empty string if not found
    const std::string& getLabel(size32 index) const;

    size32 getIndex(std::string_view label) const;

    size32 size() const;

    Category(const Category&) = delete;

    Category(Category&&) = delete;

    Category& operator=(const Category&) = delete;

    Category& operator=(Category&&) = delete;

    static constexpr size32 EMPTY_INDEX = 0;
};

using CategoryPtr = std::shared_ptr<Category>;

}  // namespace dtp

#endif
