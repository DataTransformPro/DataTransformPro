
// You may need to build the project (run Qt uic code generator) to get "ui_FunctionDialog.h" resolved

#include "FunctionDialog.h"
#include "ui_FunctionDialog.h"
#include "widget/DialogHelper.h"

#include "transform/AddFormulaWidget.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"
#include "transform/AppendWidget.h"
#include "transform/ConcatWidget.h"
#include "transform/FunctionNames.h"
#include "transform/ReplaceWidget.h"
#include "transform/SubstringWidget.h"
#include "transform/UnaryFunctionWidget.h"

static auto logger = spdlog::basic_logger_mt("FunctionDialog", dtp::LOG_FILE());

namespace dtp {

FunctionDialog::FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                               QWidget* parent)
    : QDialog(parent), ui(new Ui::FunctionDialog), _input(input), _output(output), _inField(inField), _outField(outField) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->cancelButton});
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

    else if (parent == PARENT_STRING_FUNC) {
        QString function = current->text(0).toLower();
        populateStringFunction(function);
    }
}

/**
 * fill detailFrame
 * do not throw exceptions from slot
 */
void FunctionDialog::populateFormulaFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
    ui->detailLayout->addWidget(new AddFormulaWidget(_input, _output, ui->detailFrame));
}

void FunctionDialog::populateStringFunction(const QString& function) const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));

    if (function == FUNC_APPEND) {
        ui->detailLayout->addWidget(new AppendWidget(AppendMode::Append, _input, _output, ui->detailFrame));
    } else if (function == FUNC_PREPEND) {
        ui->detailLayout->addWidget(new AppendWidget(AppendMode::Prepend, _input, _output, ui->detailFrame));
    } else if (function == FUNC_CAPITALIZE || function == FUNC_LOWERCASE || function == FUNC_UPPERCASE || function == FUNC_TRIM ||
               function == FUNC_TRIM_START || function == FUNC_TRIM_END || function == FUNC_LENGTH || function == FUNC_IS_EMPTY) {
        ui->detailLayout->addWidget(new UnaryFunctionWidget(function, _input, _output, ui->detailFrame));
    } else if (function == FUNC_CONCATENATE) {
        ui->detailLayout->addWidget(new ConcatWidget(_input, _output, ui->detailFrame));
    }
    else if (function == FUNC_REPLACE) {
        ui->detailLayout->addWidget(new ReplaceWidget(_input, _output, ui->detailFrame));
    }
    else if (function == FUNC_SUBSTRING) {
        ui->detailLayout->addWidget(new SubstringWidget(_input, _output, ui->detailFrame));
    }
}

}  // namespace dtp
