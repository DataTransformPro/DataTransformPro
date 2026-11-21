#ifndef DTP_ADDFORMULAWIDGET_H
#define DTP_ADDFORMULAWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE

namespace Ui {
class AddFormulaWidget;
}

QT_END_NAMESPACE

namespace dtp {

/**
 * expression editor for the "add" function: pick an output field, then build
 * "out.field = token token ..." from input fields, constants, operators and functions.
 */
class AddFormulaWidget : public QWidget, public TransformWidget {
    Q_OBJECT
    std::unique_ptr<Ui::AddFormulaWidget> _ui;
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    AddFormulaWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~AddFormulaWidget() override;

    AddFormulaWidget(const AddFormulaWidget&) = delete;
    AddFormulaWidget& operator=(const AddFormulaWidget&) = delete;
    AddFormulaWidget(AddFormulaWidget&&) = delete;
    AddFormulaWidget& operator=(AddFormulaWidget&&) = delete;

   public slots:
    void save();
    void cancel();

   private:
    void populateFieldCombos() const;
    void connectOperatorButtons();
    void onOutputFieldChanged(int index) const;
    void onInputFieldActivated(int index) const;
    void onAddConstant() const;
};
}  // namespace dtp

#endif  // DTP_ADDFORMULAWIDGET_H
