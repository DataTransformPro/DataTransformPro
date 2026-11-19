
// You may need to build the project (run Qt uic code generator) to get "ui_UnaryFunctionWidget.h" resolved

#include "UnaryFunctionWidget.h"
#include "ui_UnaryFunctionWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"

namespace dtp {
UnaryFunctionWidget::UnaryFunctionWidget(const QString& function, const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _input(input), _output(output), _ui(new Ui::UnaryFunctionWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &UnaryFunctionWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &UnaryFunctionWidget::cancel);
    populateFieldWidgets();

    // for (int i = 0; i < comboBox->count(); ++i) {
    //     qDebug() << i << ":" << comboBox->itemText(i);
    // }
    //select function clicked on by user
    combo::selectItem(_ui->functionCombo, function);
}

UnaryFunctionWidget::~UnaryFunctionWidget() {
    delete _ui;
}

QString UnaryFunctionWidget::functionName() {
    return _ui->functionCombo->currentText();
}

void UnaryFunctionWidget::populateFieldWidgets() const {
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
}

void UnaryFunctionWidget::setFunction(int index) {
}

void UnaryFunctionWidget::save() {
}

void UnaryFunctionWidget::cancel() {
}
}  // namespace dtp
