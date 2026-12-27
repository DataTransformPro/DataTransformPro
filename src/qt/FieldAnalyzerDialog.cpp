#include "FieldAnalyzerDialog.h"

#include <iostream>
#include <ostream>
#include <QTableWidget>

#include "ui_FieldAnalyzerDialog.h"
#include "widget/DialogHelper.h"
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
    dialog::applyButtonFrameLayout(this, _ui->bottomFrame, {_ui->loadButton, _ui->cancelButton});
    QList<int> sizes;
    sizes << 350 << 500;
    _ui->splitter->setSizes(sizes);
    _ui->fieldTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    connect(_ui->fieldTable, &QTableWidget::currentItemChanged, this, &FieldAnalyzerDialog::rowSelected);
    // analyzer drops the header for a one-line file, so start with the checkbox matching it
    _ui->hasHeaderCheck->setChecked(_analyzer->hasHeader());
    initFields(_analyzer->hasHeader());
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

void FieldAnalyzerDialog::rowSelected(const QTableWidgetItem* current, QTableWidgetItem* old) {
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

void FieldAnalyzerDialog::delimiterUpdated() {
    const QString delimiter = _ui->delimiterCombo->currentText();
    if (delimiter.isEmpty()) return;
    _analyzer->setDelimiter(delimiter.at(0).toLatin1());

    // columns are re-analyzed, so previous date format choices no longer apply
    _selectedDateFormat.clear();
    fillFieldTable(_ui->hasHeaderCheck->isChecked());
    _ui->sampleList->clear();
    _ui->typeCombo->setCurrentIndex(-1);
    _ui->dateFormatLabel->setVisible(false);
    _ui->dateCombo->setVisible(false);
}

void FieldAnalyzerDialog::outputTypeUpdated() {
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

void FieldAnalyzerDialog::fillFieldData(const QTableWidgetItem* item) {
    if (item == nullptr) return;
    QString type = item->text();
    _ui->typeCombo->setCurrentText(type);

    // each table row represents one CSV column, so the row is the analyzer's column index
    const int column = item->row();
    if (type == "Date") {
        _ui->dateFormatLabel->setVisible(true);
        _ui->dateCombo->setVisible(true);

        // what analyzer picked up
        const QSignalBlocker blocker(_ui->dateCombo);
        const std::vector<std::string> formats = _analyzer->columnDateFormats(column);
        _ui->dateCombo->clear();
        for (const std::string& f : formats) {
            _ui->dateCombo->addItem(QString::fromStdString(f));
        }

        // did user already pick a format - use that as selection
        if (_selectedDateFormat.contains(column)) {
            std::string s = _selectedDateFormat.at(column);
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
    const std::vector<std::string> values = _analyzer->columnValues(column);
    _ui->sampleList->clear();
    for (const std::string& v : values) {
        _ui->sampleList->addItem(QString::fromStdString(v));
    }
}

bool FieldAnalyzerDialog::hasHeader() const {
    return _ui->hasHeaderCheck->isChecked();
}

void FieldAnalyzerDialog::toggleColumnNames(int state) {
    const QTableWidget* w = _ui->fieldTable;
    const std::vector<std::string>& possibleHeader = _analyzer->firstLine();
    const int rows = w->rowCount();

    for (int row = 0; row < rows; row++) {
        QString field;
        if (state > 0 && row < static_cast<int>(possibleHeader.size()))  // 0 not checked, 2 if checked
            field = QString::fromStdString(possibleHeader[row]);
        else
            field = QString::fromLatin1("field ") + QString::number(row + 1);

        QTableWidgetItem* item = w->item(row, COLUMN_FIELD_NAME);
        if (item != nullptr) item->setText(field);
    }
}

void FieldAnalyzerDialog::initFields(bool hasHeader) {
    // blocked: the first addItem() selects it and would re-analyze with delimiterUpdated()
    {
        const QSignalBlocker blocker(_ui->delimiterCombo);
        for (const char c : _analyzer->delimiters()) {
            _ui->delimiterCombo->addItem(QString(QChar(c)));
        }
    }

    fillFieldTable(hasHeader);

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

void FieldAnalyzerDialog::fillFieldTable(bool hasHeader) {
    QTableWidget* w = _ui->fieldTable;

    if (w == nullptr) {
        logger->error("FieldAnalyzerDialog UI component ui->fieldTable is null, but should exist");
        return;
    }
    // blocked: removing the current row would call rowSelected() mid-rebuild
    const QSignalBlocker blocker(w);
    w->setRowCount(0);

    int currentRow = 0;
    QString date1;
    const std::vector<std::string>& possibleHeader = _analyzer->firstLine();

    int col = 0;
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
}

}  // namespace dtp
