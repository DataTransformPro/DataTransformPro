//
// Created by smerz on 14/11/2024.
//

#ifndef DTP_VECTORALGORITHM_H
#define DTP_VECTORALGORITHM_H
#include "ColumnAlgorithm.h"
#include "core/Global.h"

class VectorAlgorithm : public ColumnAlgorithm {
   public:
    virtual ~VectorAlgorithm() = default;

    virtual void process(double v) = 0;

    virtual void processNA() = 0;

    virtual bool valid() const = 0;
};

class ReduceAlgorithm : public VectorAlgorithm {
   public:
    ~ReduceAlgorithm() override = default;

    virtual double result() const = 0;
};

#endif