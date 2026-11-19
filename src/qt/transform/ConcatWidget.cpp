
// You may need to build the project (run Qt uic code generator) to get "ui_ConcatWidget.h" resolved

#include "ConcatWidget.h"
#include "ui_ConcatWidget.h"
#include "qt/widget/DialogHelper.h"

namespace dtp {
ConcatWidget::ConcatWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent) :  _input(input), _output(output), QWidget(parent), _ui(new Ui::ConcatWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &ConcatWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &ConcatWidget::cancel);
}

ConcatWidget::~ConcatWidget() {
    delete _ui;
}

void ConcatWidget::save() {
}

void ConcatWidget::cancel() {
}
}  // namespace dtp
