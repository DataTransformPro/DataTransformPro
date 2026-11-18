
// You may need to build the project (run Qt uic code generator) to get "ui_UnaryFunctionWidget.h" resolved

#include "UnaryFunctionWidget.h"
#include "ui_UnaryFunctionWidget.h"
#include "qt/widget/ComboHelper.h"

namespace dtp {
UnaryFunctionWidget::UnaryFunctionWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _input(input), _output(output), ui(new Ui::UnaryFunctionWidget) {
    ui->setupUi(this);
    populateFieldWidgets();
}

UnaryFunctionWidget::~UnaryFunctionWidget() {
    delete ui;
}

QString UnaryFunctionWidget::functionName() {
    return ui->functionCombo->currentText();
}

void UnaryFunctionWidget::populateFieldWidgets() const {
    combo::populateFieldCombo(ui->inputCombo, _input);
    combo::populateFieldCombo(ui->outputCombo, _output);
}

void UnaryFunctionWidget::setFunction(int index) {
}
}  // namespace dtp
