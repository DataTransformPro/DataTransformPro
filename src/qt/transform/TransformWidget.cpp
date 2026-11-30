#include "TransformWidget.h"
#include "qt/ErrorDialog.h"
#include "qt/widget/DialogHelper.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QComboBox>

#include <algorithm>
#include <utility>
#include <vector>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("TransformWidget", LOG_FILE());

TransformWidget::TransformWidget(MapStepPtr mapStep, FieldSpecPtr inField, FieldSpecPtr outField, QWidget* parent)
    : QWidget(parent), _mapStep(std::move(mapStep)), _inField(std::move(inField)), _outField(std::move(outField)) {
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
    if (!replaceMappings(out32)) {
        return false;
    }
    // replaceMappings freed out32, so this only fails on a bug
    if (!_mapStep->mapTransform(in32, std::move(cf), out32)) {
        logger->error("saveTransform: output {} is still mapped", out32);
        return false;
    }
    return true;
}

bool TransformWidget::isOpenedLink(const SingleTransform& tf) const {
    // compare Ids: the widget has the fields, the map step has positions
    return _inField != nullptr && _outField != nullptr && _mapStep->inputField(tf.inputPos)->id() == _inField->id() &&
           _mapStep->outputField(tf.outputPos)->id() == _outField->id();
}

bool TransformWidget::replaceMappings(size32 dest) {
    const auto& links = _mapStep->mapping();
    const auto& concats = _mapStep->concatMapping();
    const auto& formulas = _mapStep->formulaMapping();
    const bool otherMapping =
        std::ranges::any_of(links, [this, dest](const SingleTransform& tf) { return tf.outputPos == dest && !isOpenedLink(tf); }) ||
        std::ranges::find(concats, dest, &ConcatTransform::outputPos) != concats.end() ||
        std::ranges::find(formulas, dest, &FormulaTransform::outputPos) != formulas.end();
    if (otherMapping) {
        const QString field = QString::fromStdString(_mapStep->outputField(dest)->name());
        if (!dialog::askReplaceMapping(this, field)) {
            return false;
        }
        logger->info("replacing the mappings to output field '{}'", field.toStdString());
    }
    _mapStep->removeOutputMappings(dest);
    // the user changed their mind about the opened link, also when the new mapping has other fields.
    // collect first: removeMapping changes the vector that mapping() returns
    std::vector<std::pair<size32, size32>> openedLinks;
    for (const SingleTransform& tf : _mapStep->mapping()) {
        if (isOpenedLink(tf)) {
            openedLinks.emplace_back(tf.inputPos, tf.outputPos);
        }
    }
    for (const auto& [input, output] : openedLinks) {
        _mapStep->removeMapping(input, output);
    }
    return true;
}

void TransformWidget::cancelTransform() {
    emit transformCancelled();
}
} // dtp