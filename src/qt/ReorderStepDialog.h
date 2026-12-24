#ifndef DTP_REORDERSTEPDIALOG_H
#define DTP_REORDERSTEPDIALOG_H

#include "model/UserPreferenceList.h"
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
    UserPreferenceListPtr _userPreferenceList;
    Ui::ReorderStepDialog* _ui;

   public:
    ReorderStepDialog(ReorderStepPtr reorderStep, UserPreferenceListPtr userPreferenceList, QWidget* parent = nullptr);
    ~ReorderStepDialog() override;

    // writes the output field order to the step, then closes the dialog
    void accept() override;

   protected:
    // drops on the input list put the fields back in input field order, and the input list does not reorder
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void initializeDragAndDrop();

    void initializeFields() const;

    void moveAllRight() const;

    void moveAllLeft() const;

    // inserts the selected input fields at the output row; -1 appends them
    void moveSelectedRight(int row) const;

    // the output row where a drop at the output viewport point inserts fields
    int outputDropRow(const QPoint& point) const;

    void moveSelectedLeft() const;

    // keeps the input list in input field order
    void insertInputItem(QListWidgetItem* item) const;

    void applyOrder() const;
};
}  // namespace dtp

#endif  // DTP_REORDERSTEPDIALOG_H
