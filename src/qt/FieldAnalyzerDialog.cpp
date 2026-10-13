#include "FieldAnalyzerDialog.h"

#include <iostream>
#include <ostream>
#include <QTableWidget>

#include "ui_FieldAnalyzerDialog.h"
#include "spdlog/sinks/basic_file_sink.h"

namespace dtp {

static constexpr size32 COLUMN_FIELD_NAME = 0;
static constexpr size32 COLUMN_INPUT_TYPE = 1;
static constexpr size32 COLUMN_OUTPUT_TYPE = 2;
static constexpr size32 COLUMN_DETAILS = 3;

static auto logger = spdlog::basic_logger_mt("FieldAnalyzerDialog", LOG_FILE());

// analyzer should have already completed before being passed here
FieldAnalyzerDialog::FieldAnalyzerDialog(const DelimiterAnalyzerPtr& analyzer, QWidget* parent)
    : QDialog(parent), _ui(new Ui::FieldAnalyzerDialog), _analyzer(analyzer) {
    _ui->setupUi(this);
    QList<int> sizes;
    sizes << 350 << 500;
    _ui->splitter->setSizes(sizes);
    _ui->fieldTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    connect(_ui->fieldTable, &QTableWidget::currentItemChanged, this, &FieldAnalyzerDialog::rowSelected);
    initFields(true);
}

FieldAnalyzerDialog::~FieldAnalyzerDialog() {
    delete _ui;
}

InputConversionPtr FieldAnalyzerDialog::results() const {
    InputConversionPtr conv = std::make_shared<InputConversion>();
    QTableWidget* w = _ui->fieldTable;
    for (size32 row = 0; row < w->rowCount(); row++) {
        const QTableWidgetItem* inputType = w->item(row, COLUMN_INPUT_TYPE);
        const QTableWidgetItem* outputType = w->item(row, COLUMN_OUTPUT_TYPE);
        const QTableWidgetItem* details = w->item(row, COLUMN_DETAILS);

        ColumnType input = QStringToColumnType(inputType->text());
        ColumnType output = QStringToColumnType(outputType->text());

        if (output == dateColumn) {
            InputMapping mapping(row, input, output, details->text().toStdString());
            conv->addMapping(mapping);
        }
        // only add mapping if something changed by user
        else if (input != output) {
            InputMapping mapping(row, input, output);
            conv->addMapping(mapping);
        }
    }
    return conv;
}

std::string FieldAnalyzerDialog::delimiter() const {
    return _ui->delimiterCombo->currentText().toStdString();
}

void FieldAnalyzerDialog::loadClicked() {
    this->accept();
    this->close();
}

void FieldAnalyzerDialog::cancelClicked() {
    this->reject();
    this->close();
}

void FieldAnalyzerDialog::rowSelected(const QTableWidgetItem* current, QTableWidgetItem* old) const {
    if (current == nullptr) return;

    // show output type
    QTableWidgetItem* typeItem = _ui->fieldTable->item(current->row(), COLUMN_OUTPUT_TYPE);
    if (typeItem == nullptr) return;
    fillFieldData(typeItem);
}

void FieldAnalyzerDialog::dateFormatUpdated() {
    QString dateFormat = _ui->dateCombo->currentText();
    if (dateFormat.isEmpty()) return;
    _selectedDateFormat.insert_or_assign(_ui->fieldTable->currentRow(), dateFormat.toStdString());
    QTableWidgetItem* item = _ui->fieldTable->item(_ui->fieldTable->currentRow(), COLUMN_DETAILS);
    if (item == nullptr) return;
    item->setText(dateFormat);
}

void FieldAnalyzerDialog::delimiterUpdated() const {
    const QString delimiter = _ui->delimiterCombo->currentText();
    if (delimiter.isEmpty()) return;
    _analyzer->setDelimiter(delimiter.at(0).toLatin1());
}

void FieldAnalyzerDialog::outputTypeUpdated() const {
    const QString newOutputType = _ui->typeCombo->currentText();

    const QTableWidget* w = _ui->fieldTable;
    QTableWidgetItem* item = w->item(w->currentRow(), COLUMN_OUTPUT_TYPE);
    if (item != nullptr) item->setText(newOutputType);
}

// final types user has chosen
std::vector<ColumnType> FieldAnalyzerDialog::outputTypes() const {
    std::vector<ColumnType> result;
    QTableWidget* w = _ui->fieldTable;
    for (size32 row = 0; row < w->rowCount(); row++) {
        const QTableWidgetItem* item = w->item(row, COLUMN_OUTPUT_TYPE);
        result.push_back(QStringToColumnType(item->text()));
    }
    return result;
}

void FieldAnalyzerDialog::fillFieldData(const QTableWidgetItem* item) const {
    if (item == nullptr) return;
    QString type = item->text();
    _ui->typeCombo->setCurrentText(type);

    const int col = item->row();
    if (type == "Date") {
        _ui->dateFormatLabel->setVisible(true);
        _ui->dateCombo->setVisible(true);

        // what analyzer picked up
        const QSignalBlocker blocker(_ui->dateCombo);
        const std::vector<std::string> formats = _analyzer->columnDateFormats(col);
        _ui->dateCombo->clear();
        for (const std::string& f : formats) {
            _ui->dateCombo->addItem(QString::fromStdString(f));
        }

        // did user already pick a format - use that as selection
        if (_selectedDateFormat.contains(col)) {
            std::string s = _selectedDateFormat.at(col);
            _ui->dateCombo->setCurrentText(QString::fromStdString(s));
        } else {
            _ui->dateCombo->setCurrentIndex(0);
        }
        QTableWidgetItem* detailsItem = _ui->fieldTable->item(_ui->fieldTable->currentRow(), COLUMN_DETAILS);
        if (detailsItem != nullptr) {
            detailsItem->setText(_ui->dateCombo->currentText());
        }
    } else {
        _ui->dateFormatLabel->setVisible(false);
        _ui->dateCombo->setVisible(false);
        _ui->dateCombo->clear();
    }
    // sample data
    const std::vector<std::string> values = _analyzer->columnValues(col);
    _ui->sampleList->clear();
    for (const std::string& v : values) {
        _ui->sampleList->addItem(QString::fromStdString(v));
    }
}

void FieldAnalyzerDialog::toggleColumnNames(int state) const {
    const QTableWidget* w = _ui->fieldTable;
    const std::vector<std::string> possibleHeader = _analyzer->firstLine();
    const int rows = w->rowCount();

    for (int row = 0; row < rows; row++) {
        QString field;
        if (state > 0)  // 0 not checked, 2 if checked
            field = QString::fromStdString(possibleHeader[row]);
        else
            field = QString::fromLatin1("field ") + QString::number(row + 1);

        QTableWidgetItem* item = w->item(row, COLUMN_FIELD_NAME);
        if (item != nullptr) item->setText(field);
    }
}

// asssumes QTableWidget is empty
void FieldAnalyzerDialog::initFields(bool hasHeader) const {
    QTableWidget* w = _ui->fieldTable;

    if (w == nullptr) {
        logger->error("FieldAnalyzerDialog UI component ui->fieldTable is null, but should exist");
        return;
    }

    // 1. Get the current row count (which will be the index of the new, last row)
    int currentRow = w->rowCount();

    QString date1;
    std::vector<std::string> possibleHeader = _analyzer->firstLine();

    const std::vector<char> delim = _analyzer->delimiters();

    for (const char c : delim) {
        _ui->delimiterCombo->addItem(QString(QChar(c)));
    }

    int col = 0;
    // 2. Insert a new row at the end of the table
    for (const ColumnType colType : _analyzer->columns()) {
        w->insertRow(currentRow);

        QString field;
        if (hasHeader) {
            if (col < possibleHeader.size())
                field = QString::fromStdString(possibleHeader[col]);
            else
                field = QString::fromLatin1("field ") + QString::number(currentRow + 1);
        } else
            field = QString::fromLatin1("field ") + QString::number(currentRow + 1);

        w->setItem(currentRow, COLUMN_FIELD_NAME, new QTableWidgetItem(field));
        w->setItem(currentRow, COLUMN_INPUT_TYPE, new QTableWidgetItem(QString::fromStdString(columnTypeToString(colType))));
        // output data type - combo box
        w->setItem(currentRow, COLUMN_OUTPUT_TYPE, new QTableWidgetItem(QString::fromStdString(columnTypeToString(colType))));
        // details
        if (_analyzer->isDateColumn(currentRow))
            date1 = QString::fromStdString(_analyzer->columnDateFormats(currentRow).front());
        else
            date1 = "";
        w->setItem(currentRow, COLUMN_DETAILS, new QTableWidgetItem(date1));
        currentRow++;
        col++;
    }
    // init field types in order most commonly expected in data
    _ui->typeCombo->addItem(columnTypeToQString(integerColumn));
    _ui->typeCombo->addItem(columnTypeToQString(realColumn));
    _ui->typeCombo->addItem(columnTypeToQString(categoryColumn));
    _ui->typeCombo->addItem(columnTypeToQString(characterColumn));
    _ui->typeCombo->addItem(columnTypeToQString(booleanColumn));
    _ui->typeCombo->addItem(columnTypeToQString(dateColumn));
    _ui->typeCombo->addItem(columnTypeToQString(NAColumn));
    _ui->typeCombo->addItem(columnTypeToQString(unknownColumn));

    _ui->typeCombo->setCurrentIndex(-1);

    _ui->dateFormatLabel->setVisible(false);
    _ui->dateCombo->setVisible(false);
}

}  // namespace dtp
