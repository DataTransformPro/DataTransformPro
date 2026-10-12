#ifndef DTP_NumericRowVisitor_H
#define DTP_NumericRowVisitor_H

#include <vector>

#include "DataFrame.h"
#include "math/VectorAlgorithm.h"

namespace dtp {

// visits one column across all rows of a dataframe, feeding each numeric cell to every reduce
// algorithm in a single pass. Extra passes are made only for algorithms that ask for them
// (e.g. MedianAlgorithm on large columns)
class NumericRowVisitor {
    std::vector<std::shared_ptr<ReduceAlgorithm>> _algorithms;

   public:
    explicit NumericRowVisitor(std::shared_ptr<ReduceAlgorithm> algorithm);

    explicit NumericRowVisitor(std::vector<std::shared_ptr<ReduceAlgorithm>> algorithms);

    void visit(const DataFrame& df, size32 column) const;

    // result of the first algorithm
    double result() const;

   private:
    template <typename T>
    void scan(const DataFrame& df, size32 column, const std::vector<ReduceAlgorithm*>& algorithms) const;

   public:
    NumericRowVisitor(const NumericRowVisitor&) = delete;

    NumericRowVisitor(NumericRowVisitor&&) = delete;

    NumericRowVisitor& operator=(const NumericRowVisitor&) = delete;

    NumericRowVisitor& operator=(NumericRowVisitor&&) = delete;
};

}  // namespace dtp

#endif
