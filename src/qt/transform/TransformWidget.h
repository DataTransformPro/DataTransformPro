#ifndef DTP_TRANSFROMWIDGET_H
#define DTP_TRANSFROMWIDGET_H
#include "model/transform/MapStep.h"
#include "model/transform/CellFunction.h"
#include "model/transform/DataFrameSpec.h"

#include <QWidget>
#include <string>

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
    // the link (single mapping) the widget was opened from. either can be null
    FieldSpecPtr _inField;
    FieldSpecPtr _outField;

    // single field mappings, see replaceMappings. false if no field is selected (a warning is shown),
    // the user keeps the existing mapping, or there is no map step
    bool saveTransform(const QComboBox* inputCombo, const QComboBox* outputCombo, const DataFrameSpec& input, const DataFrameSpec& output, CellFunction cf,
                       std::string functionName, FunctionArgs args = {});

    // removes all mappings to dest, so a new mapping can be added. any mapping to dest other than the opened
    // mapping is replaced only if the user agrees. the opened mapping (the link the widget was opened from, or
    // the concat or formula to the opened output field) is always removed, even if dest is another field.
    // false if the user keeps the existing mapping; then nothing is removed.
    // the map step must not be null
    bool replaceMappings(size32 dest);

    // true if tf is the link the widget was opened from
    bool isOpenedLink(const SingleTransform& tf) const;

    // single mapping the widget was opened from, so the widget can show its arguments. null if there is none
    const SingleTransform* openedTransform() const;

    // concat that writes to the output field the widget was opened from. null if there is none
    const ConcatTransform* openedConcat() const;

    // formula that writes to the output field the widget was opened from. null if there is none
    const FormulaTransform* openedFormula() const;

    // emits transformCancelled. the map step is shared, so it is not changed
    void cancelTransform();

   signals:
    // emitted by a subclass after it saves its transform
    void transformSaved();

    // emitted by cancelTransform()
    void transformCancelled();

   public:
    TransformWidget(MapStepPtr mapStep, FieldSpecPtr inField, FieldSpecPtr outField, QWidget* parent = nullptr);

    ~TransformWidget() override = default;

    MapStepPtr mapStep();

    TransformWidget(const TransformWidget&) = delete;

    TransformWidget(TransformWidget&&) = delete;

    TransformWidget& operator=(const TransformWidget&) = delete;

    TransformWidget& operator=(TransformWidget&&) = delete;
};

}  // namespace dtp

#endif
