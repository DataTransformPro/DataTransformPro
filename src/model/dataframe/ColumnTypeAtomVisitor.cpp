#include "ColumnTypeAtomVisitor.h"

#include "Column.h"
#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ColumnTypeAtomVisitor", LOG_FILE());

// a column's type is the most frequent non-NA type seen in it (plurality, no minimum threshold)

// slot order matches ascending ColumnType value, so ties in columnType() resolve as before
static constexpr std::array SLOT_TYPES = {booleanColumn, integerColumn, realColumn, categoryColumn, characterColumn, dateColumn, NAColumn};

// returns slot for a counted type, or SLOT_TYPES.size() for types that are not counted
static constexpr size_t slotOf(ColumnType type) {
    for (size_t i = 0; i < SLOT_TYPES.size(); i++) {
        if (SLOT_TYPES[i] == type) return i;
    }
    return SLOT_TYPES.size();
}

static constexpr size_t NA_SLOT = slotOf(NAColumn);
static_assert(NA_SLOT < SLOT_TYPES.size(), "NAColumn must have a slot");

ColumnTypeAtomVisitor::ColumnTypeAtomVisitor(size32 columns) : _columnTypeCounts(columns) {
    // TYPE_SLOTS may be private, so the check lives in a member
    static_assert(SLOT_TYPES.size() == TYPE_SLOTS, "SLOT_TYPES and TYPE_SLOTS have drifted apart");
}

ColumnTypeAtomVisitor::~ColumnTypeAtomVisitor() = default;

void ColumnTypeAtomVisitor::expandColumns(size32 newSize) {
    if (newSize > _columnTypeCounts.size()) {
        _columnTypeCounts.resize(newSize);  // new columns are value-initialised to zero counts
    }
}

// 0-based column index
void ColumnTypeAtomVisitor::process(size32 column, ColumnType atom) {
    if (column >= _columnTypeCounts.size()) {
        logger->warn("column index out of bounds {} > {} total columns", column, _columnTypeCounts.size());
        return;
    }
    // unknown, numeric and mixed are not counted
    const size_t slot = slotOf(atom);
    if (slot < TYPE_SLOTS) ++_columnTypeCounts[column][slot];
}

ColumnType ColumnTypeAtomVisitor::columnType(size32 column) const {
    if (column >= _columnTypeCounts.size()) {
        logger->warn("column index out of bounds {} > {} total columns", column, _columnTypeCounts.size());
        return unknownColumn;
    }
    const TypeCounts& counts = _columnTypeCounts[column];

    size32 max = 0;
    ColumnType commonest = unknownColumn;

    for (size_t i = 0; i < TYPE_SLOTS; i++) {
        if (i != NA_SLOT && counts[i] > max) {
            max = counts[i];
            commonest = SLOT_TYPES[i];
        }
    }
    return commonest;
}

size32 ColumnTypeAtomVisitor::columns() const {
    return _columnTypeCounts.size();
}

}  // namespace dtp
