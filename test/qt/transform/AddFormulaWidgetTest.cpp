#include <catch2/catch_test_macros.hpp>

#include <QComboBox>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>

#include <memory>
#include <variant>

#include "helper/ApplicationHelper.h"
#include "model/arithmetic/FormulaExpression.h"
#include "qt/transform/AddFormulaWidget.h"

using namespace dtp;

namespace {

// input fields "price" (id in-price) and "qty" (id in-qty), output field "total"
DataFrameSpec inputSpec() {
    DataFrameSpec spec("input");
    spec.appendField(std::make_shared<FieldSpec>("in-price", "price", realColumn));
    spec.appendField(std::make_shared<FieldSpec>("in-qty", "qty", integerColumn));
    return spec;
}

DataFrameSpec outputSpec() {
    DataFrameSpec spec("output");
    spec.appendField(std::make_shared<FieldSpec>("out-total", "total", realColumn));
    return spec;
}

MapStepPtr mapStep() {
    return std::make_shared<MapStep>("Map", std::make_shared<Pipeline>(nullptr), inputSpec(), outputSpec());
}

// drives the widget through its .ui child widgets, as the user does
class FormulaDriver {
    AddFormulaWidget& _widget;

   public:
    explicit FormulaDriver(AddFormulaWidget& widget) : _widget(widget) {
        selectOutput();
    }

    void selectOutput() const {
        auto* output = _widget.findChild<QComboBox*>("outputCombo");
        REQUIRE(output != nullptr);
        output->setCurrentIndex(0);
    }

    void field(const int index) const {
        auto* input = _widget.findChild<QComboBox*>("inputCombo");
        REQUIRE(input != nullptr);
        emit input->activated(index);
    }

    void constant(const double value) const {
        auto* edit = _widget.findChild<QLineEdit*>("constantEdit");
        REQUIRE(edit != nullptr);
        edit->setText(QLocale().toString(value));
        click("addButton");
    }

    void click(const char* buttonName) const {
        auto* button = _widget.findChild<QPushButton*>(buttonName);
        REQUIRE(button != nullptr);
        button->click();
    }

    // operator combos in the token row, left to right. They have no object name.
    std::vector<QComboBox*> operatorCombos() const {
        std::vector<QComboBox*> combos;
        for (QComboBox* combo : _widget.findChildren<QComboBox*>()) {
            if (combo->objectName().isEmpty()) {
                combos.push_back(combo);
            }
        }
        return combos;
    }
};

Operator opAt(const FormulaExpression& expression, const size_t index) {
    return std::get<OperatorToken>(expression.tokens().at(index)).op();
}

const Id& fieldAt(const FormulaExpression& expression, const size_t index) {
    return std::get<FieldToken>(expression.tokens().at(index)).id();
}

double numberAt(const FormulaExpression& expression, const size_t index) {
    return std::get<NumberToken>(expression.tokens().at(index)).value();
}

const FormulaExpression& nestedAt(const FormulaExpression& expression, const size_t index) {
    return std::get<FormulaExpression>(expression.tokens().at(index));
}

}  // namespace

TEST_CASE("AddFormulaWidget - field, operator and constant", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    driver.field(0);
    driver.click("minusButton");
    driver.constant(2.5);
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 3);
    REQUIRE(fieldAt(expression, 0) == "in-price");
    REQUIRE(opAt(expression, 1) == Operator::minus);
    REQUIRE(numberAt(expression, 2) == 2.5);
}

TEST_CASE("AddFormulaWidget - two operands get a default plus", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    driver.field(0);
    driver.field(1);
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 3);
    REQUIRE(fieldAt(expression, 0) == "in-price");
    REQUIRE(opAt(expression, 1) == Operator::plus);
    REQUIRE(fieldAt(expression, 2) == "in-qty");
}

TEST_CASE("AddFormulaWidget - second operator replaces the first", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    driver.field(0);
    driver.click("plusButton");
    driver.click("divideButton");
    driver.constant(4);
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 3);
    REQUIRE(opAt(expression, 1) == Operator::divide);
}

TEST_CASE("AddFormulaWidget - each button maps to its operator", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const std::vector<std::pair<const char*, Operator>> buttons = {{"plusButton", Operator::plus},
                                                                   {"minusButton", Operator::minus},
                                                                   {"divideButton", Operator::divide},
                                                                   {"multiplyButton", Operator::multiply},
                                                                   {"powerButton", Operator::power}};
    for (const auto& [buttonName, op] : buttons) {
        AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
        const FormulaDriver driver(widget);

        driver.field(0);
        driver.click(buttonName);
        driver.field(1);
        widget.save();

        INFO(buttonName);
        REQUIRE(widget.expression().tokens().size() == 3);
        REQUIRE(opAt(widget.expression(), 1) == op);
    }
}

TEST_CASE("AddFormulaWidget - changed operator combo is used", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    driver.field(0);
    driver.field(1);
    const std::vector<QComboBox*> combos = driver.operatorCombos();
    REQUIRE(combos.size() == 1);
    combos[0]->setCurrentText("x");
    widget.save();

    REQUIRE(opAt(widget.expression(), 1) == Operator::multiply);
}

TEST_CASE("AddFormulaWidget - functions nest innermost first", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    // sqrt(log2(in.price))
    driver.field(0);
    driver.click("log2Button");
    driver.click("sqrtButton");
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 1);
    const FormulaExpression& outer = nestedAt(expression, 0);
    REQUIRE(outer.tokens().size() == 2);
    REQUIRE(opAt(outer, 0) == Operator::sqrt);
    const FormulaExpression& inner = nestedAt(outer, 1);
    REQUIRE(inner.tokens().size() == 2);
    REQUIRE(opAt(inner, 0) == Operator::log2);
    REQUIRE(fieldAt(inner, 1) == "in-price");
}

TEST_CASE("AddFormulaWidget - function applies to the last operand", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    // in.price x log10(100)
    driver.field(0);
    driver.click("multiplyButton");
    driver.constant(100);
    driver.click("log10Button");
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 3);
    REQUIRE(fieldAt(expression, 0) == "in-price");
    REQUIRE(opAt(expression, 1) == Operator::multiply);
    const FormulaExpression& log = nestedAt(expression, 2);
    REQUIRE(opAt(log, 0) == Operator::log10);
    REQUIRE(numberAt(log, 1) == 100.0);
}

TEST_CASE("AddFormulaWidget - save rebuilds and does not append", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    // a new widget and map step per save: a second save to the same output shows a modal "Replace Mapping" question
    {
        AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
        const FormulaDriver driver(widget);
        driver.field(0);
        widget.save();
        REQUIRE(widget.expression().tokens().size() == 1);
    }
    {
        AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
        const FormulaDriver driver(widget);
        driver.field(0);
        widget.save();
        REQUIRE(widget.expression().tokens().size() == 1);
    }
    {
        AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
        const FormulaDriver driver(widget);
        driver.field(0);
        driver.click("plusButton");
        driver.constant(1);
        widget.save();
        REQUIRE(widget.expression().tokens().size() == 3);
    }
}

TEST_CASE("AddFormulaWidget - resave after clear rebuilds expression", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const MapStepPtr step = mapStep();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, step);
    const FormulaDriver driver(widget);

    driver.field(0);
    widget.save();
    REQUIRE(widget.expression().tokens().size() == 1);

    // clear frees the output, so the next save does not show the modal "Replace Mapping" question
    step->clear();
    widget.save();
    REQUIRE(widget.expression().tokens().size() == 1);
    REQUIRE(1 == step->formulaMapping().size());

    step->clear();
    driver.click("plusButton");
    driver.constant(1);
    widget.save();
    REQUIRE(widget.expression().tokens().size() == 3);
    REQUIRE(1 == step->formulaMapping().size());
    REQUIRE(3 == step->formulaMapping()[0].expression.tokens().size());
}

TEST_CASE("AddFormulaWidget - operator first is ignored", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, mapStep());
    const FormulaDriver driver(widget);

    driver.click("plusButton");
    driver.click("sqrtButton");
    driver.field(1);
    widget.save();

    const FormulaExpression& expression = widget.expression();
    REQUIRE(expression.tokens().size() == 1);
    REQUIRE(fieldAt(expression, 0) == "in-qty");
}

TEST_CASE("AddFormulaWidget - save adds formula to map step", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const MapStepPtr step = mapStep();
    AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, step);
    const FormulaDriver driver(widget);
    bool saved = false;
    QObject::connect(&widget, &TransformWidget::transformSaved, [&saved] { saved = true; });

    driver.field(0);
    driver.click("minusButton");
    driver.constant(2.5);
    widget.save();

    REQUIRE(saved);
    REQUIRE(1 == step->formulaMapping().size());
    REQUIRE(0 == step->formulaMapping()[0].outputPos);
    REQUIRE(3 == step->formulaMapping()[0].expression.tokens().size());
}

TEST_CASE("AddFormulaWidget - reopened formula saves unchanged", "[AddFormulaWidget]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const MapStepPtr step = mapStep();
    {
        // sqrt(log2(in.price)) x 2.5 - in.qty
        AddFormulaWidget widget(inputSpec(), outputSpec(), nullptr, nullptr, step);
        const FormulaDriver driver(widget);
        driver.field(0);
        driver.click("log2Button");
        driver.click("sqrtButton");
        driver.click("multiplyButton");
        driver.constant(2.5);
        driver.click("minusButton");
        driver.field(1);
        widget.save();
    }
    REQUIRE(1 == step->formulaMapping().size());

    // opened from the formula's output field: the formula is the opened mapping, so save asks no question
    const DataFrameSpec output = outputSpec();
    const FieldSpecPtr outField = output.getField("out-total");
    AddFormulaWidget widget(inputSpec(), output, nullptr, outField, step);
    widget.save();

    REQUIRE(1 == step->formulaMapping().size());
    const FormulaExpression& expression = step->formulaMapping()[0].expression;
    REQUIRE(expression.tokens().size() == 5);
    const FormulaExpression& outer = nestedAt(expression, 0);
    REQUIRE(opAt(outer, 0) == Operator::sqrt);
    const FormulaExpression& inner = nestedAt(outer, 1);
    REQUIRE(opAt(inner, 0) == Operator::log2);
    REQUIRE(fieldAt(inner, 1) == "in-price");
    REQUIRE(opAt(expression, 1) == Operator::multiply);
    REQUIRE(numberAt(expression, 2) == 2.5);
    REQUIRE(opAt(expression, 3) == Operator::minus);
    REQUIRE(fieldAt(expression, 4) == "in-qty");
}
