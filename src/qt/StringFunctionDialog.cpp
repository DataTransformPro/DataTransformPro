
// You may need to build the project (run Qt uic code generator) to get "ui_StringFunctionDialog.h" resolved

#include "StringFunctionDialog.h"
#include "ui_StringFunctionDialog.h"

namespace dtp {
StringFunctionDialog::StringFunctionDialog(QWidget* parent) : QDialog(parent), ui(new Ui::StringFunctionDialog) {
    ui->setupUi(this);
}

StringFunctionDialog::~StringFunctionDialog() {
    delete ui;
}
}  // namespace dtp
