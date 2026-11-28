#include "TransformWidget.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QComboBox>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("TransformWidget", LOG_FILE());

TransformWidget::TransformWidget(MapStepPtr mapStep, QWidget* parent) : QWidget(parent), _mapStep(std::move(mapStep)) {
}

MapStepPtr TransformWidget::mapStep() {
    return _mapStep;
}

bool TransformWidget::saveTransform(const QComboBox* inputCombo, const QComboBox* outputCombo, const DataFrameSpec& input, const DataFrameSpec& output, CellFunction cf) {
    // field combos start with no selection (populateFieldCombo), and are empty if the spec has no fields
    if (inputCombo->currentIndex() < 0 || outputCombo->currentIndex() < 0) {
        showWarningDialog("Field Not Selected", "Select an input field and an output field.", logger);
        return false;
    }
    if (_mapStep == nullptr) {
        logger->error("saveTransform: no map step");
        return false;
    }
    const Id inputId = inputCombo->currentData().toString().toStdString();
    const Id outputId = outputCombo->currentData().toString().toStdString();
    const size32 in32 = input.getPosition(inputId);
    const size32 out32 = output.getPosition(outputId);
    _mapStep->mapTransform(in32, std::move(cf), out32);
    return true;
}

void TransformWidget::cancelTransform() {
    emit transformCancelled();
}
} // dtp