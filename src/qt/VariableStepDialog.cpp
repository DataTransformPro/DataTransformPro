
// You may need to build the project (run Qt uic code generator) to get "ui_VariableStepDialog.h" resolved

#include "VariableStepDialog.h"
#include "ui_VariableStepDialog.h"

#include <utility>


namespace dtp {
VariableStepDialog::VariableStepDialog(UserPreferenceListPtr userPreferenceList, QWidget* parent)
    : QDialog(parent), ui(new Ui::VariableStepDialog), _userPreferenceList(std::move(userPreferenceList)) {
    ui->setupUi(this);
}

VariableStepDialog::~VariableStepDialog() {
    delete ui;
}
}
