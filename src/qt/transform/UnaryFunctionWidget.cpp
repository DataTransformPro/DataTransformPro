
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

UnaryFunctionWidget::UnaryFunctionWidget(const QString& function, const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _input(input), _output(output), _ui(new Ui::UnaryFunctionWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &UnaryFunctionWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &UnaryFunctionWidget::cancel);
    populateFieldWidgets();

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

void UnaryFunctionWidget::save::save() {
    const std::optional<CellFunction> cf = toCellFunction(functionName().toStdString());
    if (!cf) {
        logger->error("No function configured for string '{}'", functionName().toStdString());
        return;
    }
    // field combos start with no selection (populateFieldCombo), and are empty if the spec has no fields
    if (_ui->inputCombo->currentIndex() < 0 || _ui->outputCombo->currentIndex() < 0) {
        showWarningDialog("Field Not Selected", "Select an input field and an output field.", logger);
        return;
    }
    const Id inputId = _ui->inputCombo->currentData().toString().toStdString();
    const Id outputId = _ui->outputCombo->currentData().toString().toStdString();
    // find positions before replacing _mapStep, so a failed save keeps the previous step
    const size32 in32 = _input.getPosition(inputId);
    const size32 out32 = _output.getPosition(outputId);
    if (_mapStep == nullptr) {
        _mapStep = std::make_shared<MapStep>("name", _input, _output);
    }
    _mapStep->mapTransform(in32, *cf, out32);
}

void UnaryFunctionWidget::cancel() {
    if (_mapStep == nullptr) {
        return;
    }
    _mapStep->clear();
}
}  // namespace dtp
