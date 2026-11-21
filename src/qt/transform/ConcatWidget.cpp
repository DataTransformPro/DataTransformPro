
// You may need to build the project (run Qt uic code generator) to get "ui_ConcatWidget.h" resolved

#include "ConcatWidget.h"
#include "ui_ConcatWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QListWidget>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("ConcatWidget", LOG_FILE());

ConcatWidget::ConcatWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent) :  _input(input), _output(output), QWidget(parent), _ui(new Ui::ConcatWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &ConcatWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &ConcatWidget::cancel);
    populateFieldWidgets();
}

ConcatWidget::~ConcatWidget() {
    delete _ui;
}

void ConcatWidget::populateFieldWidgets() const {
    _ui->inputList->setSelectionMode(QAbstractItemView::MultiSelection);
    for (const FieldSpecPtr& field : _input.fields()) {
        _ui->inputList->addItem(QString::fromStdString(field->name()));
        _ui->inputList->item(_ui->inputList->count() - 1)->setData(Qt::UserRole, QString::fromStdString(field->id()));
    }
    combo::populateFieldCombo(_ui->outputCombo, _output);
}

/**
 * selected input fields are joined in list order, not in the order the user selected them
 */
void ConcatWidget::save() {
    // the output combo starts with no selection (populateFieldCombo), and is empty if the spec has no fields
    if (_ui->outputCombo->currentIndex() < 0) {
        showWarningDialog("Field Not Selected", "Select an output field.", logger);
        return;
    }
    // find positions before replacing _mapStep, so a failed save keeps the previous step
    std::vector<size32> in32;
    for (int row = 0; row < _ui->inputList->count(); ++row) {
        const QListWidgetItem* item = _ui->inputList->item(row);
        if (item->isSelected()) {
            in32.push_back(_input.getPosition(item->data(Qt::UserRole).toString().toStdString()));
        }
    }
    if (in32.size() < 2) {
        showWarningDialog("Fields Not Selected", "Select two or more input fields.", logger);
        return;
    }
    const Id outputId = _ui->outputCombo->currentData().toString().toStdString();
    const size32 out32 = _output.getPosition(outputId);
    if (_mapStep == nullptr) {
        _mapStep = std::make_shared<MapStep>("name", _input, _output);
    }
    _mapStep->mapConcat(std::move(in32), out32);
}

void ConcatWidget::cancel() {
    cancelTransform();
}
}  // namespace dtp
