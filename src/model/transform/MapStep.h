#ifndef DTP_MAPSTEP_H
#define DTP_MAPSTEP_H
#include "InOutStep.h"

namespace dtp {

class MapStep : public InOutStep {
   public:
    MapStep(const MapStep&) = delete;

    MapStep(MapStep&&) = delete;

    MapStep& operator=(const MapStep&) = delete;

    MapStep& operator=(MapStep&&) = delete;
};

}  // namespace dtp

#endif
