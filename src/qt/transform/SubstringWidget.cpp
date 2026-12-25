
// You may need to build the project (run Qt uic code generator) to get "ui_SubstringWidget.h" resolved

#include "SubstringWidget.h"
#include "FunctionNames.h"
#include "ui_SubstringWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "model/transform/CellFunction.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <algorithm>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("SubstringWidget", LOG_FILE());

SubstringWidget::SubstringWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent)
    : TransformWidget(mapStep, inField, outField, parent), _input(input), _output(output), _ui(new Ui::SubstringWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &SubstringWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &SubstringWidget::cancel);
    connect(_ui->testButton, &QPushButton::clicked, this, &SubstringWidget::runTest);
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
    combo::selectField(_ui->inputCombo, inField);
    combo::selectField(_ui->outputCombo, outField);
    // show the range of the mapping the widget was opened from. spin boxes are 1-based inclusive
    if (const SingleTransform* tf = openedTransform()) {
        if (const auto* args = std::get_if<SubstringArgs>(&tf->functionArgs)) {
            _ui->startIndex->setValue(static_cast<int>(args->start) + 1);
            _ui->finishIndex->setValue(static_cast<int>(args->end));
        }
    }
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
    // spin boxes are 1-based inclusive (minimum 1); makeSubstring is 0-based with an exclusive end
    const auto start = static_cast<size32>(_ui->startIndex->value() - 1);
    const auto end = static_cast<size32>(_ui->finishIndex->value());
    if (!saveTransform(_ui->inputCombo, _ui->outputCombo, _input, _output, makeSubstring(start, end), std::string(FUNC_SUBSTRING),
                       SubstringArgs{.start = start, .end = end})) {
        return;
    }
    emit transformSaved();
}

void SubstringWidget::cancel() {
    cancelTransform();
}

}  // namespace dtp
