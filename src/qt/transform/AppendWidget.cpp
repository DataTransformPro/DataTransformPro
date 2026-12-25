
// You may need to build the project (run Qt uic code generator) to get "ui_AppendWidget.h" resolved

#include "AppendWidget.h"
#include "FunctionNames.h"
#include "ui_AppendWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "model/transform/CellFunction.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <qlistwidget.h>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("AppendWidget", LOG_FILE());
AppendWidget::AppendWidget(AppendMode mode, const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent)
    : _input(input), _output(output), _mode(mode), TransformWidget(mapStep, inField, outField, parent), _ui(new Ui::AppendWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &AppendWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &AppendWidget::cancel);
    populateFieldWidgets();
    combo::selectField(_ui->inputCombo, inField);
    combo::selectField(_ui->outputCombo, outField);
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
    // show the value of the mapping the widget was opened from
    if (const SingleTransform* tf = openedTransform()) {
        if (const auto* args = std::get_if<AppendArgs>(&tf->functionArgs)) {
            _ui->valueEdit->setText(QString::fromStdString(args->value));
            _value = _ui->valueEdit->text();
        }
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
    // read the edit directly: editingFinished (setValue) does not fire if the edit never had focus
    std::string value = _ui->valueEdit->text().toStdString();
    const CellFunction cf = _mode == AppendMode::Append ? makeAppend(value) : makePrepend(value);
    if (!saveTransform(_ui->inputCombo, _ui->outputCombo, _input, _output, cf, std::string(_mode == AppendMode::Append ? FUNC_APPEND : FUNC_PREPEND),
                       AppendArgs{.value = std::move(value)})) {
        return;
    }
    emit transformSaved();
}

void AppendWidget::cancel() {
    cancelTransform();
}
}  // namespace dtp
