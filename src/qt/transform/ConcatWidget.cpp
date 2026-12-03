
// You may need to build the project (run Qt uic code generator) to get "ui_ConcatWidget.h" resolved

#include "ConcatWidget.h"
#include "ui_ConcatWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "qt/ErrorDialog.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QFormLayout>
#include <QHash>
#include <QLineEdit>
#include <QListWidget>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("ConcatWidget", LOG_FILE());

namespace {
// Test It rows below the sample rows: Result and the Test button
constexpr int FIXED_TEST_ROWS = 2;
// sample line edits keep the id of their input field, so a typed value survives a rebuild
constexpr auto FIELD_ID = "fieldId";
// minimum width of the Test It sample edits, which are not in ConcatWidget.ui
constexpr int SAMPLE_MIN_WIDTH = 250;
}  // namespace

ConcatWidget::ConcatWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent) :  _input(input), _output(output), TransformWidget(mapStep, inField, outField, parent), _ui(new Ui::ConcatWidget) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &ConcatWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &ConcatWidget::cancel);
    connect(_ui->testButton, &QPushButton::clicked, this, &ConcatWidget::runTest);
    populateFieldWidgets();

    // the app stylesheet (QLineEdit min-width: 3em) replaces the minimumSize from ConcatWidget.ui when the edit is polished
    const int resultWidth = _ui->resultText->minimumWidth();
    _ui->resultText->ensurePolished();
    _ui->resultText->setMinimumWidth(resultWidth);

    connect(_ui->inputList, &QListWidget::itemSelectionChanged, this, [this] {
        updatePreview();
        updateSampleRows();
    });
    connect(_ui->outputCombo, &QComboBox::currentIndexChanged, this, &ConcatWidget::updatePreview);
    connect(_ui->separatorEdit, &QLineEdit::textChanged, this, &ConcatWidget::updatePreview);

    // selecting emits itemSelectionChanged/currentIndexChanged, which update the preview and sample rows.
    // an existing concat to the output field shows its input fields and separator, else the opened input field is selected
    if (const ConcatTransform* concat = openedConcat()) {
        for (const size32 pos : concat->inputPos) {
            const QString id = QString::fromStdString(_mapStep->inputField(pos)->id());
            for (int row = 0; row < _ui->inputList->count(); ++row) {
                QListWidgetItem* item = _ui->inputList->item(row);
                if (item->data(Qt::UserRole).toString() == id) {
                    item->setSelected(true);
                }
            }
        }
        _ui->separatorEdit->setText(QString::fromStdString(concat->separator));
    } else if (inField != nullptr) {
        for (int row = 0; row < _ui->inputList->count(); ++row) {
            QListWidgetItem* item = _ui->inputList->item(row);
            if (item->data(Qt::UserRole).toString().toStdString() == inField->id()) {
                item->setSelected(true);
            }
        }
    }
    combo::selectField(_ui->outputCombo, outField);
    updatePreview();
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

std::vector<int> ConcatWidget::selectedRows() const {
    std::vector<int> rows;
    for (int row = 0; row < _ui->inputList->count(); ++row) {
        if (_ui->inputList->item(row)->isSelected()) {
            rows.push_back(row);
        }
    }
    return rows;
}

// e.g. out.FullName = in.First + " " + in.Last
void ConcatWidget::updatePreview() const {
    const std::vector<int> rows = selectedRows();
    if (rows.empty() && _ui->outputCombo->currentIndex() < 0) {
        _ui->previewText->clear();
        return;
    }
    const QString separator = _ui->separatorEdit->text();
    const QString join = separator.isEmpty() ? " + " : QString(R"( + "%1" + )").arg(separator);
    QStringList inputs;
    for (const int row : rows) {
        inputs << "in." + _ui->inputList->item(row)->text();
    }
    const QString output = _ui->outputCombo->currentIndex() < 0 ? "out.?" : "out." + _ui->outputCombo->currentText();
    _ui->previewText->setText(output + " = " + inputs.join(join));
}

void ConcatWidget::updateSampleRows() const {
    QFormLayout* form = _ui->formLayout;
    QHash<QString, QString> samples;
    while (form->rowCount() > FIXED_TEST_ROWS) {
        if (const auto* edit = qobject_cast<QLineEdit*>(form->itemAt(0, QFormLayout::FieldRole)->widget()); edit != nullptr) {
            samples.insert(edit->property(FIELD_ID).toString(), edit->text());
        }
        form->removeRow(0);  // deletes the row's label and edit
    }
    int formRow = 0;
    for (const int row : selectedRows()) {
        const QListWidgetItem* item = _ui->inputList->item(row);
        const QString id = item->data(Qt::UserRole).toString();
        // the layout takes ownership of the edit
        auto* edit = new QLineEdit(samples.value(id, item->text()));
        edit->setProperty(FIELD_ID, id);
        form->insertRow(formRow++, item->text(), edit);
        // the app stylesheet (QLineEdit min-width: 3em) replaces a minimum width set before the edit is polished
        edit->ensurePolished();
        edit->setMinimumWidth(SAMPLE_MIN_WIDTH);
    }
    _ui->resultText->clear();
}

// joins the sample values in list order, the same as MapStep::execute
void ConcatWidget::runTest() const {
    QStringList values;
    for (int row = 0; row < _ui->formLayout->rowCount() - FIXED_TEST_ROWS; ++row) {
        if (const auto* edit = qobject_cast<QLineEdit*>(_ui->formLayout->itemAt(row, QFormLayout::FieldRole)->widget()); edit != nullptr) {
            values << edit->text();
        }
    }
    _ui->resultText->setText(values.join(_ui->separatorEdit->text()));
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
    std::vector<size32> in32;
    for (const int row : selectedRows()) {
        in32.push_back(_input.getPosition(_ui->inputList->item(row)->data(Qt::UserRole).toString().toStdString()));
    }
    if (in32.size() < 2) {
        showWarningDialog("Fields Not Selected", "Select two or more input fields.", logger);
        return;
    }
    const Id outputId = _ui->outputCombo->currentData().toString().toStdString();
    const size32 out32 = _output.getPosition(outputId);
    if (_mapStep == nullptr) {
        logger->error("ConcatWidget::save: no map step");
        return;
    }
    if (!replaceMappings(out32)) {
        return;
    }
    // replaceMappings freed out32, so this only fails on a bug
    if (!_mapStep->mapConcat(std::move(in32), out32, _ui->separatorEdit->text().toStdString())) {
        logger->error("ConcatWidget::save: output {} is still mapped", out32);
        return;
    }
    emit transformSaved();
}

void ConcatWidget::cancel() {
    cancelTransform();
}
}  // namespace dtp
