#include "TransformWidget.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QComboBox>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("TransformWidget", LOG_FILE());

TransformWidget::TransformWidget() {
}

MapStepPtr TransformWidget::mapStep() {
    return _mapStep;
}

void TransformWidget::saveTransform(const QComboBox* inputCombo, const QComboBox* outputCombo, const DataFrameSpec& input, const DataFrameSpec& output, CellFunction cf) {
    // field combos start with no selection (populateFieldCombo), and are empty if the spec has no fields
    if (inputCombo->currentIndex() < 0 || outputCombo->currentIndex() < 0) {
        showWarningDialog("Field Not Selected", "Select an input field and an output field.", logger);
        return;
    }
    const Id inputId = inputCombo->currentData().toString().toStdString();
    const Id outputId = outputCombo->currentData().toString().toStdString();
    // find positions before replacing _mapStep, so a failed save keeps the previous step
    const size32 in32 = input.getPosition(inputId);
    const size32 out32 = output.getPosition(outputId);
    if (_mapStep == nullptr) {
        _mapStep = std::make_shared<MapStep>("name", input, output);
    }
    _mapStep->mapTransform(in32, std::move(cf), out32);
}

void TransformWidget::cancelTransform() {
    // _mapStep is null until the first successful saveTransform()
    if (_mapStep == nullptr) {
        return;
    }
    _mapStep->clear();
}
} // dtp