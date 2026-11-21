#ifndef DTP_TRANSFROMWIDGET_H
#define DTP_TRANSFROMWIDGET_H
#include "model/transform/MapStep.h"

namespace dtp {

/**
 * Interface for all transform widgets, which manage converting input fields into output fields
 */
class TransformWidget {
   protected:
    MapStepPtr _mapStep = nullptr;

   public:
    TransformWidget();

    virtual ~TransformWidget() = default;

    MapStepPtr mapStep();

    TransformWidget(const TransformWidget&) = delete;

    TransformWidget(TransformWidget&&) = delete;

    TransformWidget& operator=(const TransformWidget&) = delete;

    TransformWidget& operator=(TransformWidget&&) = delete;
};

}  // namespace dtp

#endif
