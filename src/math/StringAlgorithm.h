#ifndef DTP_STRINGALGORITHM_H
#define DTP_STRINGALGORITHM_H
#include <string>
#include <vector>
#include <unordered_map>

#include "ColumnAlgorithm.h"
#include "CountedItem.h"
#include "Hash.h"
#include "Math.h"
#include "core/Global.h"

namespace dtp {

static constexpr size32 STRING_ALGO_MAX_COMMON_VALUES = 5;

class StringAlgorithm : public ColumnAlgorithm {
    size32 _shortest = DTP_INTEGER_MAX;
    size32 _longest = 0;
    size32 _emptyCount = 0;
    size64 _rows = 0;
    size32 _maxCommonValues = STRING_ALGO_MAX_COMMON_VALUES;

    // owning std::string keys - process() only borrows its argument, callers may pass a
    // view into a short-lived buffer, so the count map must not retain the view itself.
    // transparent hash lets process() look up by std::string_view without allocating
    std::unordered_map<std::string, size32, TransparentStringHash, std::equal_to<>> _valueCount;
    std::vector<CountedItem<std::string>> _commonValues;

   public:
    explicit StringAlgorithm(size32 topN = STRING_ALGO_MAX_COMMON_VALUES);

    ~StringAlgorithm() override = default;

    void process(std::string_view val);

    size32 shortest() const;

    size32 longest() const;

    void setRows(size64 rows);

    size32 emptyCount() const;

    // highest count first - descending order
    const std::vector<CountedItem<std::string>>& commonValues() const;

    void calculate() override;
};

}  // namespace dtp

#endif
