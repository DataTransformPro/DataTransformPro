
// You may need to build the project (run Qt uic code generator) to get "ui_AppendWidget.h" resolved

#include "AppendWidget.h"
#include "ui_AppendWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"

#include <qlistwidget.h>

namespace dtp {
AppendWidget::AppendWidget(AppendMode mode, const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : _input(input), _output(output), _mode(mode), QWidget(parent), _ui(new Ui::AppendWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &AppendWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &AppendWidget::cancel);
    populateFieldWidgets();
    switch (mode) {
        case AppendMode::Append:
            _ui->title->setText(tr("Append String to a Field"));
            _ui->stringLabel->setText(tr("Append String"));
            break;
        case AppendMode::Prepend:
            _ui->title->setText(tr("Prepend String to a Field"));
            _ui->stringLabel->setText(tr("Prepend String"));
            break;
    }
}

AppendWidget::~AppendWidget() {
    delete _ui;
}

void AppendWidget::populateFieldWidgets() const {
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
}

void AppendWidget::setValue() {
    _value = _ui->valueEdit->text();
}

void AppendWidget::save() {
}

void AppendWidget::cancel() {
}
}  // namespace dtp
