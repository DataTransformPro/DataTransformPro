#ifndef DTP_NumericRowVisitor_H
#define DTP_NumericRowVisitor_H

#include "DataFrame.h"
#include "math/VectorAlgorithm.h"

namespace dtp {

// visits one column across all rows of a dataframe, feeding each numeric cell to a reduce algorithm
class NumericRowVisitor {
    std::shared_ptr<ReduceAlgorithm> _algorithm;

   public:
    explicit NumericRowVisitor(std::shared_ptr<ReduceAlgorithm> algorithm);

    void visit(const DataFrame& df, size32 column) const;

    double result() const;

   private:
    template <typename T>
    void scan(const DataFrame& df, size32 column) const;

   public:
    NumericRowVisitor(const NumericRowVisitor&) = delete;

    NumericRowVisitor(NumericRowVisitor&&) = delete;

    NumericRowVisitor& operator=(const NumericRowVisitor&) = delete;

    NumericRowVisitor& operator=(NumericRowVisitor&&) = delete;
};

}  // namespace dtp

#endif
