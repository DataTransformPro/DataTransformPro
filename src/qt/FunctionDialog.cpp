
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



namespace dtp {

static auto logger = spdlog::basic_logger_mt("FunctionDialog", dtp::LOG_FILE());

FunctionDialog::FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                               const MapStepPtr& mapStep, const QString& function, QWidget* parent)
    : QDialog(parent), ui(new Ui::FunctionDialog), _input(input), _output(output), _inField(inField), _outField(outField), _mapStep(mapStep) {
    ui->setupUi(this);
    ui->functionTree->expandToDepth(0);
    connect(ui->functionTree, &QTreeWidget::currentItemChanged, this, &FunctionDialog::onFunctionTreeItemChanged);
    selectFunction(function);
}

/**
 * select the function's leaf item, which shows its transform widget (onFunctionTreeItemChanged).
 * no-op if function is empty or no leaf has that name
 */
void FunctionDialog::selectFunction(const QString& function) {
    if (function.isEmpty()) {
        return;
    }
    // MatchFixedString without MatchCaseSensitive ignores case: box names are lowercase, tree items are not always
    for (QTreeWidgetItem* item : ui->functionTree->findItems(function, Qt::MatchFixedString | Qt::MatchRecursive)) {
        if (item->childCount() == 0) {
            ui->functionTree->setCurrentItem(item);
            return;
        }
    }
    logger->warn("selectFunction: no function named '{}'", function.toStdString());
}

FunctionDialog::~FunctionDialog() {
    delete ui;
}

void FunctionDialog::onFunctionTreeItemChanged(QTreeWidgetItem* current) {
    if (current == nullptr || current->childCount() > 0) {
        // only leaf nodes are actually functions we need to process
        return;
    }
    auto parent = current->parent()->text(0).toLower();
    if (parent == PARENT_NUMERIC_FUNC) {
        populateFormulaFunction();
    }

    else if (parent == PARENT_STRING_FUNC) {
        const QString function = current->text(0).toLower();
        populateStringFunction(function);
    }
}

/**
 * show widget in detailFrame. accept the dialog when the widget saves its transform, reject it when the widget cancels
 */
void FunctionDialog::addTransformWidget(TransformWidget* widget) {
    ui->detailLayout->addWidget(widget);
    connect(widget, &TransformWidget::transformSaved, this, &QDialog::accept);
    connect(widget, &TransformWidget::transformCancelled, this, &QDialog::reject);
}

/**
 * fill detailFrame
 * do not throw exceptions from slot
 */
void FunctionDialog::populateFormulaFunction() {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
    addTransformWidget(new AddFormulaWidget(_input, _output, _inField, _outField, _mapStep, ui->detailFrame));
}

void FunctionDialog::populateStringFunction(const QString& function) {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));

    if (function == FUNC_APPEND) {
        addTransformWidget(new AppendWidget(AppendMode::Append, _input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    } else if (function == FUNC_PREPEND) {
        addTransformWidget(new AppendWidget(AppendMode::Prepend, _input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    } else if (function == FUNC_CAPITALIZE || function == FUNC_LOWERCASE || function == FUNC_UPPERCASE || function == FUNC_TRIM ||
               function == FUNC_TRIM_START || function == FUNC_TRIM_END || function == FUNC_LENGTH || function == FUNC_IS_EMPTY) {
        addTransformWidget(new UnaryFunctionWidget(function, _input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    } else if (function == FUNC_CONCATENATE) {
        addTransformWidget(new ConcatWidget(_input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    }
    else if (function == FUNC_REPLACE) {
        addTransformWidget(new ReplaceWidget(_input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    }
    else if (function == FUNC_SUBSTRING) {
        addTransformWidget(new SubstringWidget(_input, _output, _inField, _outField, _mapStep, ui->detailFrame));
    }
}

}  // namespace dtp
