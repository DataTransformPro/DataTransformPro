
// You may need to build the project (run Qt uic code generator) to get "ui_MapStepDialog.h" resolved

#include "MapStepDialog.h"
#include "ui_MapStepDialog.h"
#include "widget/DialogHelper.h"

namespace dtp {
MapStepDialog::MapStepDialog(QWidget* parent) : QDialog(parent), ui(new Ui::MapStepDialog) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->saveButton, ui->cancelButton});
}

MapStepDialog::~MapStepDialog() {
    delete ui;
}
}  // namespace dtp
