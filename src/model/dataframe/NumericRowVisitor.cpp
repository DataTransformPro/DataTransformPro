#include "NumericRowVisitor.h"

#include <cstdint>
#include <stdexcept>

#include "core/StrUtil.h"
#include "math/VectorAlgorithm.h"

namespace dtp {

NumericRowVisitor::NumericRowVisitor(std::shared_ptr<ReduceAlgorithm> algorithm) : NumericRowVisitor(std::vector{std::move(algorithm)}) {
}

NumericRowVisitor::NumericRowVisitor(std::vector<std::shared_ptr<ReduceAlgorithm>> algorithms) : _algorithms(std::move(algorithms)) {
    if (_algorithms.empty()) throw std::invalid_argument("NumericRowVisitor requires at least one algorithm");
    for (const std::shared_ptr<ReduceAlgorithm>& algorithm : _algorithms)
        if (algorithm == nullptr) throw std::invalid_argument("NumericRowVisitor requires a non-null algorithm");
}

// visit column
void NumericRowVisitor::visit(const DataFrame& df, size32 column) const {
    std::vector<ReduceAlgorithm*> pending;
    pending.reserve(_algorithms.size());
    for (const std::shared_ptr<ReduceAlgorithm>& algorithm : _algorithms) pending.push_back(algorithm.get());

    // type dispatch is done once per column, not per cell
    const ColumnType type = df.metadata()->columnType(column);
    while (!pending.empty()) {
        switch (type) {
            case integerColumn:
                // 64-bit so values beyond 2^31 aren't silently dropped as unparsable
                scan<std::int64_t>(df, column, pending);
                break;
            case realColumn:
                scan<double>(df, column, pending);
                break;
            default:
                break;
        }
        // rescan only for the algorithms that need another pass
        std::erase_if(pending, [](ReduceAlgorithm* algorithm) { return !algorithm->nextPass(); });
    }
    for (const std::shared_ptr<ReduceAlgorithm>& algorithm : _algorithms) algorithm->calculate();
}

// reads just the one cell per row rather than fetching the whole row
template <typename T>
void NumericRowVisitor::scan(const DataFrame& df, size32 column, const std::vector<ReduceAlgorithm*>& algorithms) const {
    const size64 rows = df.rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::optional<T> val = strutil::parseNumber<T>(df.at(column, i));
        if (!val.has_value()) continue;
        const double v = static_cast<double>(*val);
        for (ReduceAlgorithm* algorithm : algorithms) algorithm->process(v);
    }
}

double NumericRowVisitor::result() const {
    return _algorithms.front()->result();
}

}  // namespace dtp
