//
// Created by smerz on 14/11/2024.
//

#ifndef DTP_VECTORALGORITHM_H
#define DTP_VECTORALGORITHM_H
#include "ColumnAlgorithm.h"
#include "core/Global.h"

namespace dtp {

class VectorAlgorithm : public ColumnAlgorithm {
   public:
    ~VectorAlgorithm() override = default;

    virtual void process(double v) = 0;

    virtual void processNA() = 0;

    virtual bool valid() const = 0;

    // ends the current pass over the values. true means the caller must process() the same values
    // again and then call nextPass() again. Single pass algorithms never need another
    virtual bool nextPass() { return false; }
};

class ReduceAlgorithm : public VectorAlgorithm {
   public:
    ~ReduceAlgorithm() override = default;

    virtual double result() const = 0;
};

}  // namespace dtp

#endif
