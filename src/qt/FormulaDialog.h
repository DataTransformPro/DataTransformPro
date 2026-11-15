
#ifndef DTP_FORMULADIALOG_H
#define DTP_FORMULADIALOG_H

#include "model/transform/FieldSpec.h"
#include "model/transform/DataFrameSpec.h"
#include <QDialog>

class QTreeWidgetItem;

QT_BEGIN_NAMESPACE

namespace Ui {
class FormulaDialog;
}

QT_END_NAMESPACE

namespace dtp {

class FormulaDialog : public QDialog {
    Q_OBJECT
    Ui::FormulaDialog* ui;
    DataFrameSpec _input;
    DataFrameSpec _output;
    FieldSpecPtr _inField;
    FieldSpecPtr _outField;

   public:
    FormulaDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                   QWidget* parent = nullptr);
    ~FormulaDialog() override;

   private:
    void onFunctionTreeItemChanged(QTreeWidgetItem* current) const;

    void populateFormulaFunction() const;
    void populateStringFunction() const;
};
}  // namespace dtp

#endif  // DTP_FORMULADIALOG_H
