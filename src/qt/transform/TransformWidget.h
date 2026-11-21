#ifndef DTP_TRANSFROMWIDGET_H
#define DTP_TRANSFROMWIDGET_H
#include "model/transform/MapStep.h"
#include "model/transform/CellFunction.h"
#include "model/transform/DataFrameSpec.h"

class QComboBox;

namespace dtp {

/**
 * Interface for all transform widgets, which manage converting input fields into output fields
 */
class TransformWidget {
   protected:
    MapStepPtr _mapStep = nullptr;

    // single field mappings
    void saveTransform(const QComboBox* inputCombo, const QComboBox* outputCombo, const DataFrameSpec& input, const DataFrameSpec& output, CellFunction cf);

    void cancelTransform();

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
