
// You may need to build the project (run Qt uic code generator) to get "ui_UnaryFunctionWidget.h" resolved

#include "UnaryFunctionWidget.h"
#include "ui_UnaryFunctionWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "model/transform/CellFunction.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {
static auto logger = spdlog::basic_logger_mt("UnaryFunctionWidget", LOG_FILE());

UnaryFunctionWidget::UnaryFunctionWidget(const QString& function, const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent)
    : TransformWidget(mapStep, inField, outField, parent), _input(input), _output(output), _ui(new Ui::UnaryFunctionWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &UnaryFunctionWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &UnaryFunctionWidget::cancel);
    populateFieldWidgets();
    combo::selectField(_ui->inputCombo, inField);
    combo::selectField(_ui->outputCombo, outField);

    // select function clicked on by user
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

void UnaryFunctionWidget::save() {
    const std::optional<CellFunction> cf = toCellFunction(functionName().toStdString());
    if (!cf) {
        logger->error("No function configured for string '{}'", functionName().toStdString());
        return;
    }
    if (!saveTransform(_ui->inputCombo, _ui->outputCombo, _input, _output, *cf, functionName().toStdString())) {
        return;
    }
    emit transformSaved();
}

void UnaryFunctionWidget::cancel() {
    cancelTransform();
}
}  // namespace dtp
