
#ifndef DTP_FUNCTIONDIALOG_H
#define DTP_FUNCTIONDIALOG_H

#include "model/transform/FieldSpec.h"
#include "model/transform/DataFrameSpec.h"
#include <QDialog>

class QTreeWidgetItem;

QT_BEGIN_NAMESPACE

namespace Ui {
class FunctionDialog;
}

QT_END_NAMESPACE

namespace dtp {

class FunctionDialog : public QDialog {
    Q_OBJECT
    Ui::FunctionDialog* ui;
    DataFrameSpec _input;
    DataFrameSpec _output;
    FieldSpecPtr _inField;
    FieldSpecPtr _outField;

   public:
    FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                   QWidget* parent = nullptr);
    ~FunctionDialog() override;

   private:
    void onFunctionTreeItemChanged(QTreeWidgetItem* current) const;

    void populateFormulaFunction() const;
    void populateStringFunction(const QString& function) const;
};
}  // namespace dtp

#endif  // DTP_FUNCTIONDIALOG_H
