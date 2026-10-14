#ifndef DTP_COLUMNTYPEATOMVISITOR_H
#define DTP_COLUMNTYPEATOMVISITOR_H
#include <array>
#include <vector>

#include "core/Global.h"

namespace dtp {

enum ColumnType : unsigned char;

/* Counts the guessed ColumnType of each cell per column and reports the most frequent non-NA
 * type. Drives column type guessing in DelimiterAnalyzer and DataFrameMetadata::setupColumnTypes.
 */
class ColumnTypeAtomVisitor {
    // dense per-type slots (ColumnType values are sparse), in ascending ColumnType order
    static constexpr size_t TYPE_SLOTS = 7;
    using TypeCounts = std::array<size32, TYPE_SLOTS>;

    // per-column counts of each type, indexed by column then type slot
    std::vector<TypeCounts> _columnTypeCounts;

   public:
    explicit ColumnTypeAtomVisitor(size32 columns);

    ~ColumnTypeAtomVisitor();

    void process(size32 column, ColumnType atom);

    ColumnType columnType(size32 column) const;

    void expandColumns(size32 newSize);

    size32 columns() const;

    ColumnTypeAtomVisitor(const ColumnTypeAtomVisitor&) = delete;
    ColumnTypeAtomVisitor(ColumnTypeAtomVisitor&&) = delete;
    ColumnTypeAtomVisitor& operator=(const ColumnTypeAtomVisitor&) = delete;
    ColumnTypeAtomVisitor& operator=(ColumnTypeAtomVisitor&&) = delete;
};

}  // namespace dtp

#endif
