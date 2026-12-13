#ifndef DTP_REORDERSTEPDIALOG_H
#define DTP_REORDERSTEPDIALOG_H

#include "model/transform/ReorderStep.h"

#include <QDialog>

class QListWidgetItem;

QT_BEGIN_NAMESPACE

namespace Ui {
class ReorderStepDialog;
}

QT_END_NAMESPACE

namespace dtp {
class ReorderStepDialog : public QDialog {
    Q_OBJECT
    ReorderStepPtr _reorderStep;
    Ui::ReorderStepDialog* _ui;

   public:
    explicit ReorderStepDialog(ReorderStepPtr reorderStep, QWidget* parent = nullptr);
    ~ReorderStepDialog() override;

    // writes the output field order to the step, then closes the dialog
    void accept() override;

   private:
    void initializeFields() const;

    void moveAllRight() const;

    void moveAllLeft() const;

    void moveSelectedRight() const;

    void moveSelectedLeft() const;

    // keeps the input list in input field order
    void insertInputItem(QListWidgetItem* item) const;

    void applyOrder() const;
};
}  // namespace dtp

#endif  // DTP_REORDERSTEPDIALOG_H
