
// You may need to build the project (run Qt uic code generator) to get "ui_FunctionDialog.h" resolved

#include "FunctionDialog.h"
#include "ui_FunctionDialog.h"
#include "widget/DialogHelper.h"

#include "transform/AddFunctionWidget.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QGridLayout>

static auto logger = spdlog::basic_logger_mt("FunctionDialog", dtp::LOG_FILE());

namespace dtp {

FunctionDialog::FunctionDialog(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QDialog(parent), ui(new Ui::FunctionDialog), _input(input), _output(output) {
    ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, ui->buttonFrame, {ui->saveButton, ui->cancelButton});
    ui->functionTree->expandToDepth(0);
    auto layout = new QGridLayout();
    ui->detailFrame->setLayout(layout);
    connect(ui->functionTree, &QTreeWidget::currentItemChanged, this, &FunctionDialog::onFunctionTreeItemChanged);
}

FunctionDialog::~FunctionDialog() {
    delete ui;
}

void FunctionDialog::onFunctionTreeItemChanged(QTreeWidgetItem* current) {
    if (current == nullptr) {
        return;
    }
    if (current->text(0) == "add") {
        populateAddFunction();
    }
}

/**
 * fill detailFrame
 */
void FunctionDialog::populateAddFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));

    auto* grid = dynamic_cast<QGridLayout*>(ui->detailFrame->layout());
    if (grid == nullptr) {
        throw std::runtime_error("Could not find grid layout for detail frame");
    }
    grid->addWidget(new AddFunctionWidget(_input, _output, ui->detailFrame), 0, 0);
}

void FunctionDialog::populateSubtractFunction() const {
    qDeleteAll(ui->detailFrame->findChildren<QWidget*>(Qt::FindDirectChildrenOnly));
}
}  // namespace dtp
