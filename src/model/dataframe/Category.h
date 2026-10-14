#ifndef DTP_CATEGORY_H
#define DTP_CATEGORY_H
#include <deque>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

#include "core/Global.h"
#include "math/Hash.h"

namespace dtp {

/**
 * Models categorical variables
 * indices are 1-based, 0 means empty
 * supports 2^32 categories
 */
class Category {
    std::string _name;
    // label for internal index i is at _labels[i - 1]; deque (not vector) so references returned by
    // getLabel() stay valid as labels are added (CategoryAlgorithm keys on them)
    std::deque<std::string> _labels;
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
