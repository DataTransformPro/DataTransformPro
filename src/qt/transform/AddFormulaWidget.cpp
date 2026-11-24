#include "AddFormulaWidget.h"
#include "qt/widget/ComboHelper.h"
#include "qt/widget/DialogHelper.h"
#include "qt/ErrorDialog.h"
#include "ui_AddFormulaWidget.h"

#include "io/Directory.h"
#include "spdlog/sinks/basic_file_sink.h"

#include <QComboBox>
#include <QDoubleValidator>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <iostream>

namespace dtp {
static auto logger = spdlog::basic_logger_mt("AddFormulaWidget", LOG_FILE());

namespace {
const QStringList BINARY_OPERATORS = {"+", "-", "/", "x", "^"};

// last token widget of the expression, nullptr when the expression is empty
QWidget* lastToken(const QHBoxLayout* tokens) {
    if (tokens->count() == 0) {
        return nullptr;
    }
    return tokens->itemAt(tokens->count() - 1)->widget();
}

// operator in the preview row. The user can change it later.
QComboBox* createOperatorCombo(const QString& op) {
    auto* combo = new QComboBox();
    combo->setFixedWidth(20);
    combo->addItems(BINARY_OPERATORS);
    combo->setCurrentText(op);
    return combo;
}

// give label a "Delete" context menu. onDelete is called when the user selects it.
template <typename OnDelete>
void addDeleteMenu(QLabel* label, OnDelete onDelete) {
    label->setContextMenuPolicy(Qt::CustomContextMenu);
    QObject::connect(label, &QLabel::customContextMenuRequested, label, [label, onDelete](const QPoint& pos) {
        QMenu menu;
        const QAction* deleteAction = menu.addAction("Delete");
        if (menu.exec(label->mapToGlobal(pos)) != deleteAction) {
            return;
        }
        onDelete(label);
    });
}

// operand (field or constant) label. Delete removes the operand, and the operator to its right if present.
QLabel* createOperandLabel(const QString& text, QHBoxLayout* tokens) {
    auto* label = new QLabel(text);
    label->setFrameShape(QFrame::StyledPanel);
    addDeleteMenu(label, [tokens](QLabel* operand) {
        const int index = tokens->indexOf(operand);
        if (index < 0) {
            return;
        }
        if (index + 1 < tokens->count()) {
            QWidget* right = tokens->itemAt(index + 1)->widget();
            if (qobject_cast<QComboBox*>(right) != nullptr) {
                tokens->removeWidget(right);
                right->deleteLater();
            }
        }
        tokens->removeWidget(operand);
        operand->deleteLater();  // called from the label's own signal
    });
    return label;
}

// two operands in sequence get a default "+" between them
void appendOperand(QHBoxLayout* tokens, QLabel* operand) {
    if (qobject_cast<QLabel*>(lastToken(tokens)) != nullptr) {
        tokens->addWidget(createOperatorCombo("+"));
    }
    tokens->addWidget(operand);
}

// an operator needs an operand on its left. A second operator replaces the last one.
void appendOperator(QHBoxLayout* tokens, const QString& op) {
    QWidget* last = lastToken(tokens);
    if (last == nullptr) {
        return;
    }
    if (auto* combo = qobject_cast<QComboBox*>(last)) {
        combo->setCurrentText(op);
        return;
    }
    tokens->addWidget(createOperatorCombo(op));
}

// wrap the last operand, e.g. "in.price" -> "sqrt(in.price)"
void applyFunction(const QHBoxLayout* tokens, const QString& function) {
    auto* operand = qobject_cast<QLabel*>(lastToken(tokens));
    if (operand == nullptr) {
        return;
    }
    operand->setText(QString("%1(%2)").arg(function, operand->text()));
}

// show rich text on a button, e.g. "log<sub>2</sub>". QPushButton::setText does not render HTML,
// so a label is laid over the button.
void buttonRichText(QPushButton* button, const QString& html) {
    auto* layout = new QHBoxLayout(button);
    auto* label = new QLabel(html);
    // the label does not reliably inherit the button font (20pt bold in the .ui file) under the QSS
    label->setFont(button->font());
    label->setAlignment(Qt::AlignCenter);
    // mouse clicks pass through the label to the button
    label->setAttribute(Qt::WA_TransparentForMouseEvents);
    layout->addWidget(label);
    layout->setContentsMargins(2, 2, 2, 2);
}

// button text with a subscript, e.g. ("log", "10") -> log₁₀
void buttonSubscriptText(QPushButton* button, const QString& text, const QString& subscript) {
    buttonRichText(button, QString("%1<sub>%2</sub>").arg(text, subscript));
}

// button text with a superscript, e.g. ("x", "n") -> xⁿ
void buttonSuperscriptText(QPushButton* button, const QString& text, const QString& superscript) {
    buttonRichText(button, QString("%1<sup>%2</sup>").arg(text, superscript));
}
}  // namespace

// layout (expression_tab.svg, see AddFormulaWidget.ui): 3 columns - left | gap | right
// row 0: title, row 1: input combo + output combo, rows 2-3: operators + constant,
// row 4: preview, row 5: spare
AddFormulaWidget::AddFormulaWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent)
    : QWidget(parent), _ui(std::make_unique<Ui::AddFormulaWidget>()), _input(input), _output(output) {
    _ui->setupUi(this);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});
    connect(_ui->saveButton, &QPushButton::clicked, this, &AddFormulaWidget::save);
    connect(_ui->cancelButton, &QPushButton::clicked, this, &AddFormulaWidget::cancel);
    populateFieldCombos();
    connectOperatorButtons();

    _ui->outLabel->hide();
    _ui->equalsLabel->hide();
    addDeleteMenu(_ui->outLabel, [this](QLabel*) { _ui->outputCombo->setCurrentIndex(-1); });

    _ui->constantEdit->setValidator(new QDoubleValidator(_ui->constantEdit));

    connect(_ui->outputCombo, &QComboBox::currentIndexChanged, this, &AddFormulaWidget::onOutputFieldChanged);
    connect(_ui->inputCombo, &QComboBox::activated, this, &AddFormulaWidget::onInputFieldActivated);
    connect(_ui->addButton, &QPushButton::clicked, this, &AddFormulaWidget::onAddConstant);

    buttonSuperscriptText(_ui->powerButton, "x", "n");
    buttonSubscriptText(_ui->log10Button, "log", "10");
    buttonSubscriptText(_ui->log2Button, "log", "2");

    // SQRT
    _ui->sqrtButton->setText("\u221A");


}

// out of line so ~unique_ptr<Ui::AddFormulaWidget> sees the complete type
AddFormulaWidget::~AddFormulaWidget() = default;

void AddFormulaWidget::populateFieldCombos() const {
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
}

// operator and function buttons are in the .ui file. The tooltip is the operator or function name.
void AddFormulaWidget::connectOperatorButtons() {
    QHBoxLayout* tokens = _ui->tokenLayout;
    for (QPushButton* button : {_ui->plusButton, _ui->minusButton, _ui->divideButton, _ui->multiplyButton, _ui->powerButton}) {
        const QString op = button->toolTip();
        connect(button, &QPushButton::clicked, this, [tokens, op] { appendOperator(tokens, op); });
    }
    for (QPushButton* button : {_ui->sqrtButton, _ui->log10Button, _ui->log2Button}) {
        const QString function = button->toolTip();
        connect(button, &QPushButton::clicked, this, [tokens, function] { applyFunction(tokens, function); });
    }
}

void AddFormulaWidget::onOutputFieldChanged(const int index) const {
    _ui->outLabel->setVisible(index >= 0);
    _ui->equalsLabel->setVisible(index >= 0);
    if (index >= 0) {
        _ui->outLabel->setText("out." + _ui->outputCombo->currentText());
    }
}

// each input selection appends a field. Reset so the same field can be selected again.
void AddFormulaWidget::onInputFieldActivated(const int index) const {
    if (index < 0) {
        return;
    }
    auto* operand = createOperandLabel("in." + _ui->inputCombo->itemText(index), _ui->tokenLayout);
    operand->setProperty("fieldId", _ui->inputCombo->itemData(index));
    appendOperand(_ui->tokenLayout, operand);
    _ui->inputCombo->setCurrentIndex(-1);
}

void AddFormulaWidget::onAddConstant() const {
    if (!_ui->constantEdit->hasAcceptableInput()) {
        return;
    }
    appendOperand(_ui->tokenLayout, createOperandLabel(_ui->constantEdit->text(), _ui->tokenLayout));
    _ui->constantEdit->clear();
}

void AddFormulaWidget::save() {
    // the output combo starts with no selection (populateFieldCombo), and is empty if the spec has no fields
    if (_ui->outputCombo->currentIndex() < 0) {
        showWarningDialog("Field Not Selected", "Select an output field.", logger);
        return;
    }
    // the input combo resets after each selection, so the expression holds the input fields.
    // an operator cannot be first, so a non-empty expression has an operand.
    if (_ui->tokenLayout->count() == 0) {
        showWarningDialog("Formula Empty", "Add an input field or a constant to the formula.", logger);
        return;
    }
}

void AddFormulaWidget::cancel() {
}
}  // namespace dtp
