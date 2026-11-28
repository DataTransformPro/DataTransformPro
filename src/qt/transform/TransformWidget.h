#ifndef DTP_TRANSFROMWIDGET_H
#define DTP_TRANSFROMWIDGET_H
#include "model/transform/MapStep.h"
#include "model/transform/CellFunction.h"
#include "model/transform/DataFrameSpec.h"

#include <QWidget>

class QComboBox;

namespace dtp {

/**
 * Base class for all transform widgets, which manage converting input fields into output fields
 */
class TransformWidget : public QWidget {
    Q_OBJECT

   protected:
    // shared with the caller (MapStepDialog), which owns all mappings of the step
    MapStepPtr _mapStep;

    // single field mappings. false if no field is selected (a warning is shown) or there is no map step
    bool saveTransform(const QComboBox* inputCombo, const QComboBox* outputCombo, const DataFrameSpec& input, const DataFrameSpec& output, CellFunction cf);

    // emits transformCancelled. the map step is shared, so it is not changed
    void cancelTransform();

   signals:
    // emitted by a subclass after it saves its transform
    void transformSaved();

    // emitted by cancelTransform()
    void transformCancelled();

   public:
    explicit TransformWidget(MapStepPtr mapStep, QWidget* parent = nullptr);

    ~TransformWidget() override = default;

    MapStepPtr mapStep();

    TransformWidget(const TransformWidget&) = delete;

    TransformWidget(TransformWidget&&) = delete;

    TransformWidget& operator=(const TransformWidget&) = delete;

    TransformWidget& operator=(TransformWidget&&) = delete;
};

}  // namespace dtp

#endif
