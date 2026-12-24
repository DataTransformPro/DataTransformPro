
#ifndef DTP_VARIABLESTEPDIALOG_H
#define DTP_VARIABLESTEPDIALOG_H

#include "model/UserPreferenceList.h"

#include <QDialog>

QT_BEGIN_NAMESPACE

namespace Ui {
class VariableStepDialog;
}

QT_END_NAMESPACE

namespace dtp {
class VariableStepDialog : public QDialog {
    Q_OBJECT

   public:
    explicit VariableStepDialog(UserPreferenceListPtr userPreferenceList, QWidget* parent = nullptr);
    ~VariableStepDialog() override;

   private:
    Ui::VariableStepDialog* ui;
    UserPreferenceListPtr _userPreferenceList;
};
}  // namespace dtp

#endif  // DTP_VARIABLESTEPDIALOG_H
