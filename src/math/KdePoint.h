#ifndef DTP_KDEPOINT_H
#define DTP_KDEPOINT_H

#include <memory>
#include <vector>

namespace dtp {

struct KdePoint {
    double x = 0.0;
    double estimate = 0.0;
};

using DensityVectorPtr = std::shared_ptr<std::vector<KdePoint>>;
using DensityVector = std::vector<KdePoint>;

}  // namespace dtp

#endif
