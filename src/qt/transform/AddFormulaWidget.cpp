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
#include <QLocale>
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

OperatorToken binaryOperatorTokenFromUI(const QString& op) {
    if (op.isEmpty()) {
        return OperatorToken(Operator::nil);
    }
    if (op == '/') return OperatorToken(Operator::divide);
    if (op == 'x' || op == '*') return OperatorToken(Operator::multiply);
    if (op == '+') return OperatorToken(Operator::plus);
    if (op == '-') return OperatorToken(Operator::minus);
    if (op == '^') return OperatorToken(Operator::power);

    return OperatorToken(Operator::nil);
}

// function button tooltip -> operator, e.g. "log2" -> Operator::log2
OperatorToken functionTokenFromUI(const QString& function) {
    if (function == "sqrt") return OperatorToken(Operator::sqrt);
    if (function == "log10") return OperatorToken(Operator::log10);
    if (function == "log2") return OperatorToken(Operator::log2);

    return OperatorToken(Operator::nil);
}

// operand label -> token. The label holds a "fieldId" or a "constant" property, and the
// functions applied to it, innermost first. Each function wraps the operand in a nested
// expression, e.g. sqrt(log2(in.price)) -> (sqrt (log2 in.price))
FormulaToken operandToken(const QLabel* operand) {
    const QVariant fieldId = operand->property("fieldId");
    FormulaToken token = fieldId.isValid() ? FormulaToken(FieldToken(fieldId.toString().toStdString()))
                                           : FormulaToken(NumberToken(operand->property("constant").toDouble()));
    for (const QString& function : operand->property("functions").toStringList()) {
        FormulaExpression wrapped;
        wrapped.addToken(functionTokenFromUI(function));
        wrapped.addToken(std::move(token));
        token = std::move(wrapped);
    }
    return token;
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

// wrap the last operand, e.g. "in.price" -> "sqrt(in.price)"
void applyFunction(const QHBoxLayout* tokens, const QString& function) {
    auto* operand = qobject_cast<QLabel*>(lastToken(tokens));
    if (operand == nullptr) {
        return;
    }
    operand->setText(QString("%1(%2)").arg(function, operand->text()));
    operand->setProperty("functions", operand->property("functions").toStringList() << function);
}

// reverse of binaryOperatorTokenFromUI. nil and unknown operators show as "+"
QString binaryOperatorToUI(const Operator op) {
    switch (op) {
        case Operator::minus: return "-";
        case Operator::divide: return "/";
        case Operator::multiply: return "x";
        case Operator::power: return "^";
        default: return "+";
    }
}

// reverse of functionTokenFromUI. empty if op is not a function
QString functionToUI(const Operator op) {
    switch (op) {
        case Operator::sqrt: return "sqrt";
        case Operator::log10: return "log10";
        case Operator::log2: return "log2";
        default: return {};
    }
}

// reverse of operandToken's wrapping: (sqrt (log2 in.price)) -> in.price, with functions {"log2", "sqrt"} (innermost first)
const FormulaToken& unwrapFunctions(const FormulaToken& token, QStringList& functions) {
    const auto* wrapped = std::get_if<FormulaExpression>(&token);
    if (wrapped == nullptr || wrapped->tokens().size() != 2) {
        return token;
    }
    const auto* function = std::get_if<OperatorToken>(&wrapped->tokens()[0]);
    if (function == nullptr || functionToUI(function->op()).isEmpty()) {
        return token;
    }
    const FormulaToken& inner = unwrapFunctions(wrapped->tokens()[1], functions);
    functions << functionToUI(function->op());
    return inner;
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
AddFormulaWidget::AddFormulaWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent)
    : TransformWidget(mapStep, inField, outField, parent), _ui(std::make_unique<Ui::AddFormulaWidget>()), _input(input), _output(output) {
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

    // currentIndexChanged shows out.field. the input combo resets after each selection, so inField becomes the first operand
    combo::selectField(_ui->outputCombo, outField);
    if (const FormulaTransform* formula = openedFormula()) {
        // the formula to the opened output field is shown, so the user can change it
        restoreExpression(formula->expression);
    } else {
        combo::selectField(_ui->inputCombo, inField);
        onInputFieldActivated(_ui->inputCombo->currentIndex());
    }

    buttonSuperscriptText(_ui->powerButton, "x", "n");
    buttonSubscriptText(_ui->log10Button, "log", "10");
    buttonSubscriptText(_ui->log2Button, "log", "2");

    // SQRT
    _ui->sqrtButton->setText("\u221A");
}

// out of line so ~unique_ptr<Ui::AddFormulaWidget> sees the complete type
AddFormulaWidget::~AddFormulaWidget() = default;

const FormulaExpression& AddFormulaWidget::expression() const {
    return _expression;
}

void AddFormulaWidget::populateFieldCombos() const {
    combo::populateFieldCombo(_ui->inputCombo, _input);
    combo::populateFieldCombo(_ui->outputCombo, _output);
}

// operator and function buttons are in the .ui file. The tooltip is the operator or function name.
void AddFormulaWidget::connectOperatorButtons() {
    QHBoxLayout* tokens = _ui->tokenLayout;
    for (QPushButton* button : {_ui->plusButton, _ui->minusButton, _ui->divideButton, _ui->multiplyButton, _ui->powerButton}) {
        const QString op = button->toolTip();
        connect(button, &QPushButton::clicked, this, [this, op] { appendOperator(op); });
    }
    for (QPushButton* button : {_ui->sqrtButton, _ui->log10Button, _ui->log2Button}) {
        const QString function = button->toolTip();
        connect(button, &QPushButton::clicked, this, [tokens, function] { applyFunction(tokens, function); });
    }
}

void AddFormulaWidget::onOutputFieldChanged(const int index) {
    _ui->outLabel->setVisible(index >= 0);
    _ui->equalsLabel->setVisible(index >= 0);
    if (index >= 0) {
        _ui->outLabel->setText("out." + _ui->outputCombo->currentText());
    }
}

// each input selection appends a field. Reset so the same field can be selected again.
void AddFormulaWidget::onInputFieldActivated(const int index) {
    if (index < 0) {
        return;
    }
    auto* operand = createOperandLabel("in." + _ui->inputCombo->itemText(index), _ui->tokenLayout);
    operand->setProperty("fieldId", _ui->inputCombo->itemData(index));
    appendOperand(operand);
    _ui->inputCombo->setCurrentIndex(-1);
}

void AddFormulaWidget::onAddConstant() {
    if (!_ui->constantEdit->hasAcceptableInput()) {
        return;
    }
    auto* operand = createOperandLabel(_ui->constantEdit->text(), _ui->tokenLayout);
    // the validator accepts the text in the default locale, so convert it with the same locale
    operand->setProperty("constant", QLocale().toDouble(_ui->constantEdit->text()));
    appendOperand(operand);
    _ui->constantEdit->clear();
}

// two operands in sequence get a default "+" between them
void AddFormulaWidget::appendOperand(QLabel* operand) {
    QHBoxLayout* tokens = _ui->tokenLayout;
    if (qobject_cast<QLabel*>(lastToken(tokens)) != nullptr) {
        tokens->addWidget(createOperatorCombo("+"));
    }
    tokens->addWidget(operand);
}

// an operator needs an operand on its left. A second operator replaces the last one.
void AddFormulaWidget::appendOperator(const QString& op) {
    QHBoxLayout* tokens = _ui->tokenLayout;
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

// the token widgets are the source of truth: the user can delete operands, change operators
// and apply functions after a token is added, so rebuild the expression from the widgets
void AddFormulaWidget::buildExpression() {
    _expression.clear();
    const QHBoxLayout* tokens = _ui->tokenLayout;
    for (int i = 0; i < tokens->count(); ++i) {
        QWidget* widget = tokens->itemAt(i)->widget();
        if (const auto* combo = qobject_cast<QComboBox*>(widget)) {
            _expression.addToken(binaryOperatorTokenFromUI(combo->currentText()));
        } else if (const auto* operand = qobject_cast<QLabel*>(widget)) {
            _expression.addToken(operandToken(operand));
        }
    }

}

/**
 * Top level tokens alternate operand, operator, operand... An operand is a field, a constant, or a nested
 * expression made by a function (operandToken). Other nested expressions cannot be shown, and are logged and skipped.
 */
void AddFormulaWidget::restoreExpression(const FormulaExpression& expression) {
    QHBoxLayout* tokens = _ui->tokenLayout;
    for (const FormulaToken& token : expression.tokens()) {
        if (const auto* op = std::get_if<OperatorToken>(&token)) {
            tokens->addWidget(createOperatorCombo(binaryOperatorToUI(op->op())));
            continue;
        }
        QStringList functions;
        const FormulaToken& operand = unwrapFunctions(token, functions);
        QLabel* label = nullptr;
        if (const auto* field = std::get_if<FieldToken>(&operand)) {
            const QString id = QString::fromStdString(field->id());
            const int index = _ui->inputCombo->findData(id);
            // a field removed from the input spec still shows, so the user can see and delete it
            label = createOperandLabel("in." + (index >= 0 ? _ui->inputCombo->itemText(index) : QString("?")), tokens);
            label->setProperty("fieldId", id);
        } else if (const auto* number = std::get_if<NumberToken>(&operand)) {
            label = createOperandLabel(QLocale().toString(number->value(), 'g', QLocale::FloatingPointShortest), tokens);
            label->setProperty("constant", number->value());
        } else {
            logger->warn("restoreExpression: skipped a nested expression that is not a function");
            continue;
        }
        tokens->addWidget(label);
        for (const QString& function : functions) {
            applyFunction(tokens, function);
        }
    }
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
    // deleting the last operand leaves the operator on its left
    if (qobject_cast<QLabel*>(lastToken(_ui->tokenLayout)) == nullptr) {
        showWarningDialog("Formula Incomplete", "Add an input field or a constant after the last operator.", logger);
        return;
    }
    if (_mapStep == nullptr) {
        logger->error("AddFormulaWidget::save: no map step");
        return;
    }
    buildExpression();
    const Id outputId = _ui->outputCombo->currentData().toString().toStdString();
    const size32 out32 = _output.getPosition(outputId);
    if (!replaceMappings(out32)) {
        return;
    }
    // replaceMappings freed out32, and the expression is not empty, so this only fails on a bug
    if (!_mapStep->mapFormula(_expression, out32)) {
        logger->error("AddFormulaWidget::save: output {} is still mapped", out32);
        return;
    }
    emit transformSaved();
}

void AddFormulaWidget::cancel() {
    cancelTransform();
}
}  // namespace dtp
