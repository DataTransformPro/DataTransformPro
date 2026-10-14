#ifndef DTP_KDEPOINT_H
#define DTP_KDEPOINT_H

#include <memory>
#include <vector>

namespace dtp {

struct KdePoint {
    double x = 0.0;
    double estimate = 0.0;
};

// read-only once built: the curve is shared across threads (worker -> stats cache -> UI)
using DensityVectorPtr = std::shared_ptr<const std::vector<KdePoint>>;
using DensityVector = std::vector<KdePoint>;

}  // namespace dtp

#endif
