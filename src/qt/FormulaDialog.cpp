
// You may need to build the project (run Qt uic code generator) to get "ui_FormulaDialog.h" resolved

#include "FormulaDialog.h"
#include "ui_FormulaDialog.h"
#include "widget/DialogHelper.h"

#include "transform/AddFormulaWidget.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "transform/AddStringFunctionWidget.h"

static auto logger = spdlog::basic_logger_mt("FormulaDialog", dtp::LOG_FILE());

namespace dtp {

FormulaDialog::FormulaDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                               QWidget* parent)
    : QDialog(parent), ui(new Ui::FormulaDialog), _input(input), _output(output), _inField(inField), _outField(outField) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->saveButton, ui->cancelButton});
    ui->functionTree->expandToDepth(0);
    connect(ui->functionTree, &QTreeWidget::currentItemChanged, this, &FormulaDialog::onFunctionTreeItemChanged);
}

FormulaDialog::~FormulaDialog() {
    delete ui;
}

void FormulaDialog::onFunctionTreeItemChanged(QTreeWidgetItem* current) const {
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
void FormulaDialog::populateFormulaFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
    ui->detailLayout->addWidget(new AddFormulaWidget(_input, _output, ui->detailFrame));
}

void FormulaDialog::populateStringFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
    //TODO
    //ui->detailLayout->addWidget(new AddStringFunctionWidget(_input, _output, ui->detailFrame));
}
}  // namespace dtp
