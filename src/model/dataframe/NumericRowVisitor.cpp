#include "NumericRowVisitor.h"

#include <stdexcept>

#include "core/StrUtil.h"
#include "math/VectorAlgorithm.h"

namespace dtp {

NumericRowVisitor::NumericRowVisitor(std::shared_ptr<ReduceAlgorithm> algorithm) : _algorithm(std::move(algorithm)) {
    if (_algorithm == nullptr) throw std::invalid_argument("NumericRowVisitor requires a non-null algorithm");
}

// visit column
void NumericRowVisitor::visit(const DataFrame& df, size32 column) const {
    // type dispatch is done once per column, not per cell
    switch (df.metadata()->columnType(column)) {
        case integerColumn:
            scan<int>(df, column);
            break;
        case realColumn:
            scan<double>(df, column);
            break;
        default:
            break;
    }
    _algorithm->calculate();
}

// reads just the one cell per row rather than fetching the whole row
template <typename T>
void NumericRowVisitor::scan(const DataFrame& df, size32 column) const {
    const size64 rows = df.rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::optional<T> val = strutil::parseNumber<T>(df.at(column,i));
        if (val.has_value()) _algorithm->process(val.value());
    }
}

double NumericRowVisitor::result() const {
    return _algorithm->result();
}

}  // namespace dtp
