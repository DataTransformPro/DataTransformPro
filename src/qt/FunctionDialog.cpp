
// You may need to build the project (run Qt uic code generator) to get "ui_FunctionDialog.h" resolved

#include "FunctionDialog.h"
#include "ui_FunctionDialog.h"
#include "widget/DialogHelper.h"

#include "transform/AddFunctionWidget.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

static auto logger = spdlog::basic_logger_mt("FunctionDialog", dtp::LOG_FILE());

namespace dtp {

FunctionDialog::FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                               QWidget* parent)
    : QDialog(parent), ui(new Ui::FunctionDialog), _input(input), _output(output), _inField(inField), _outField(outField) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->saveButton, ui->cancelButton});
    ui->functionTree->expandToDepth(0);
    connect(ui->functionTree, &QTreeWidget::currentItemChanged, this, &FunctionDialog::onFunctionTreeItemChanged);
}

FunctionDialog::~FunctionDialog() {
    delete ui;
}

void FunctionDialog::onFunctionTreeItemChanged(QTreeWidgetItem* current) const {
    if (current == nullptr || current->childCount() > 0) {
        // only leaf nodes are actually functions we need to process
        return;
    }
    auto parent = current->parent()->text(0).toLower();
    if (parent == "numeric") {
        populateFormulaFunction();
    }
    else if (parent == "string") {
        populateStringFunction();
    }
}

/**
 * fill detailFrame
 * do not throw exceptions from slot
 */
void FunctionDialog::populateFormulaFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
    ui->detailLayout->addWidget(new AddFunctionWidget(_input, _output, ui->detailFrame));
}

void FunctionDialog::populateStringFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
}
}  // namespace dtp
