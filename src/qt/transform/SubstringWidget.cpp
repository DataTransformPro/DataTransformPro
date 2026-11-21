
// You may need to build the project (run Qt uic code generator) to get "ui_SubstringWidget.h" resolved

#include "SubstringWidget.h"
#include "ui_SubstringWidget.h"
#include "qt/widget/DialogHelper.h"

#include <algorithm>

namespace dtp {

SubstringWidget::SubstringWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _input(input), _output(output), _ui(new Ui::SubstringWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &SubstringWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &SubstringWidget::cancel);
    connect(_ui->testButton, &QPushButton::clicked, this, &SubstringWidget::runTest);
}

SubstringWidget::~SubstringWidget() {
    delete _ui;
}

/**
 * start and finish are 1-based and inclusive. finish past the end is clamped to the end of the sample.
 */
void SubstringWidget::runTest() {
    const QString sample = _ui->sampleText->text();
    const qsizetype start = _ui->startIndex->value();
    const qsizetype finish = std::min<qsizetype>(_ui->finishIndex->value(), sample.size());

    if (start > finish) {
        _ui->resultText->clear();
        return;
    }
    _ui->resultText->setText(sample.mid(start - 1, finish - start + 1));
}

void SubstringWidget::save() {
}

void SubstringWidget::cancel() {
}

}  // namespace dtp
