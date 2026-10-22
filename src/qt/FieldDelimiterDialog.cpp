// You may need to build the project (run Qt uic code generator) to get "ui_FieldDelimiterDialog.h" resolved

#include "FieldDelimiterDialog.h"

#include "ui_FieldDelimiterDialog.h"
#include "widget/DialogHelper.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("FieldDelimiterDialog", LOG_FILE());

FieldDelimiterDialog::FieldDelimiterDialog(QWidget* parent, const std::vector<std::string>& candidates) : QDialog(parent), _ui(new Ui::FieldDelimiterDialog) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->okButton, _ui->cancelButton});
    for (const std::string& c : candidates) {
        const QString label = c == "\t" ? QStringLiteral("TAB") : QString::fromStdString(c);
        _ui->comboBox->addItem(label, QString::fromStdString(c));
    }
}

FieldDelimiterDialog::~FieldDelimiterDialog() {
    delete _ui;
}

void FieldDelimiterDialog::delimiterUpdated(int index) {
    if (index < 0) return;
    _delimiter = _ui->comboBox->itemData(index).toString().toStdString();
    logger->debug("delimiter updated to: [{}]", _delimiter);
}

}  // namespace dtp
