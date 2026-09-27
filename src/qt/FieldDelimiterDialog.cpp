// You may need to build the project (run Qt uic code generator) to get "ui_FieldDelimiterDialog.h" resolved

#include "FieldDelimiterDialog.h"

#include "ui_FieldDelimiterDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("FieldDelimiterDialog", LOG_FILE());

FieldDelimiterDialog::FieldDelimiterDialog(QWidget* parent, const std::vector<std::string>& candidates) : QDialog(parent), _ui(new Ui::FieldDelimiterDialog) {
    _ui->setupUi(this);
    for (const std::string& c : candidates) {
        if (c == "\t")
            _ui->comboBox->addItem("TAB");
        else
            _ui->comboBox->addItem(QString::fromStdString(c));
    }
}

FieldDelimiterDialog::~FieldDelimiterDialog() {
    delete _ui;
}

void FieldDelimiterDialog::delimiterUpdated(size32 index) {
    _delimiter = _ui->comboBox->itemText(index).toStdString();
    logger->debug("delimiter updated to: [{}]", _delimiter);
}

}  // namespace dtp
