#ifndef DTP_ADDFORMULAWIDGET_H
#define DTP_ADDFORMULAWIDGET_H

#include "model/arithmetic/FormulaExpression.h"
#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE

class QLabel;

namespace Ui {
class AddFormulaWidget;
}

QT_END_NAMESPACE

namespace dtp {

/**
 * expression editor for the "add" function: pick an output field, then build
 * "out.field = token token ..." from input fields, constants, operators and functions.
 */
class AddFormulaWidget : public TransformWidget {
    Q_OBJECT
    std::unique_ptr<Ui::AddFormulaWidget> _ui;
    DataFrameSpec _input;
    DataFrameSpec _output;
    FormulaExpression _expression;

   public:
    AddFormulaWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent = nullptr);
    ~AddFormulaWidget() override;

    AddFormulaWidget(const AddFormulaWidget&) = delete;
    AddFormulaWidget& operator=(const AddFormulaWidget&) = delete;
    AddFormulaWidget(AddFormulaWidget&&) = delete;
    AddFormulaWidget& operator=(AddFormulaWidget&&) = delete;

    // expression built by the last successful save()
    const FormulaExpression& expression() const;

   public slots:
    void save();
    void cancel();

   private:
    void populateFieldCombos() const;
    void connectOperatorButtons();
    void onOutputFieldChanged(int index);
    void onInputFieldActivated(int index);
    void onAddConstant();
    void appendOperand(QLabel* operand);
    void appendOperator(const QString& op);
    void buildExpression();
    // token widgets for expression: the reverse of buildExpression
    void restoreExpression(const FormulaExpression& expression);
};
}  // namespace dtp

#endif  // DTP_ADDFORMULAWIDGET_H
