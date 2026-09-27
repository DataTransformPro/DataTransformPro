#ifndef DTP_COLUMNALGORITHM_H
#define DTP_COLUMNALGORITHM_H

namespace dtp {

class ColumnAlgorithm {
   public:
    virtual ~ColumnAlgorithm() = default;
    virtual void calculate() = 0;
};

}  // namespace dtp

#endif
