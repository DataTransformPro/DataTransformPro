#ifndef DTP_COLUMNALGORITHM_H
#define DTP_COLUMNALGORITHM_H

class ColumnAlgorithm {
   public:
    virtual ~ColumnAlgorithm() = default;
    virtual void calculate() = 0;
};
#endif
