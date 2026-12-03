
#ifndef DTP_FUNCTIONDIALOG_H
#define DTP_FUNCTIONDIALOG_H

#include "model/transform/FieldSpec.h"
#include "model/transform/DataFrameSpec.h"
#include "model/transform/MapStep.h"
#include <QDialog>

class QTreeWidgetItem;

QT_BEGIN_NAMESPACE

namespace Ui {
class FunctionDialog;
}

QT_END_NAMESPACE

namespace dtp {

class TransformWidget;

class FunctionDialog : public QDialog {
    Q_OBJECT
    Ui::FunctionDialog* ui;
    DataFrameSpec _input;
    DataFrameSpec _output;
    FieldSpecPtr _inField;
    FieldSpecPtr _outField;
    MapStepPtr _mapStep;

   public:
    // function: name of the function to select at start (any case), e.g. "lowercase". empty or unknown selects nothing
    FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                   const MapStepPtr& mapStep, const QString& function = {}, QWidget* parent = nullptr);
    ~FunctionDialog() override;

   private:
    void onFunctionTreeItemChanged(QTreeWidgetItem* current);
    void selectFunction(const QString& function);

    void populateFormulaFunction();
    void populateStringFunction(const QString& function);
    void addTransformWidget(TransformWidget* widget);
};
}  // namespace dtp

#endif  // DTP_FUNCTIONDIALOG_H
