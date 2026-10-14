#ifndef DTP_CATEGORYALGO_H
#define DTP_CATEGORYALGO_H

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "ColumnAlgorithm.h"
#include "CountedItem.h"
#include "core/Global.h"
#include "model/dataframe/Category.h"

namespace dtp {

// one label's count and percentage, kept together so they can't be mispaired
struct LabelStatistic {
    std::string_view label;  // view of the Category-owned label
    size32 count = 0;
    double percent = 0.0;
};

// Counts labels of an already-loaded category column (unlike CategoryConverter, which runs during load).
class CategoryAlgorithm : public ColumnAlgorithm {
    CategoryPtr _category;
    size32 _rows = 0;
    std::unordered_map<std::string_view, size32> _labelCounts;
    std::vector<LabelStatistic> _labelStatistics;  // built by calculate(), highest count first

   public:
    explicit CategoryAlgorithm(const std::string& columnName);

    void process(std::string_view cell);

    void calculate() override;

    size32 rows() const ;

    CategoryPtr category() const;

    // count per label, same order as labelStatistics(); valid after calculate()
    std::vector<StringCount> labelCounts() const;

    // count and percentage per label, highest count first (ties broken by label); valid after calculate()
    const std::vector<LabelStatistic>& labelStatistics() const;

    CategoryAlgorithm(const CategoryAlgorithm&) = delete;

    CategoryAlgorithm(CategoryAlgorithm&&) = delete;

    CategoryAlgorithm& operator=(const CategoryAlgorithm&) = delete;

    CategoryAlgorithm& operator=(CategoryAlgorithm&&) = delete;
};

}  // namespace dtp

#endif
