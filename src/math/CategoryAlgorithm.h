#ifndef DTP_CATEGORYALGO_H
#define DTP_CATEGORYALGO_H

#include <vector>

#include "ColumnAlgorithm.h"
#include "CountedItem.h"
#include "core/Global.h"
#include "model/dataframe/Category.h"

namespace dtp {

// this is used on a known category column, after its loaded so differs from CategoryConverter
// count lables
class CategoryAlgorithm : public ColumnAlgorithm {
    CategoryPtr _category;
    size32 _rows = 0;
    std::unordered_map<std::string_view, size32> _labelCounts;
    std::unordered_map<std::string_view, double> _labelPercentages;

   public:
    explicit CategoryAlgorithm(const std::string& columnName);

    void process(std::string_view cell);

    void calculate() override;

    size32 rows() const ;

    CategoryPtr category() const;

    std::vector<StringCount> labelCounts() const;

    std::vector<StringPercentage> labelPercentages() const;

    CategoryAlgorithm(const CategoryAlgorithm&) = delete;

    CategoryAlgorithm(CategoryAlgorithm&&) = delete;

    CategoryAlgorithm& operator=(const CategoryAlgorithm&) = delete;

    CategoryAlgorithm& operator=(CategoryAlgorithm&&) = delete;
};

}  // namespace dtp

#endif
