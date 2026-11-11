
#ifndef DTP_FUNCTIONDIALOG_H
#define DTP_FUNCTIONDIALOG_H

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

   public:
    FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~FunctionDialog() override;

   private:
    void onFunctionTreeItemChanged(QTreeWidgetItem* current);

    void populateAddFunction() const;
    void populateSubtractFunction() const;

};
}  // namespace dtp

#endif  // DTP_FUNCTIONDIALOG_H
