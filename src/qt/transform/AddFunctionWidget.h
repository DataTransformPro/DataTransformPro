#ifndef DTP_ADDFUNCTIONWIDGET_H
#define DTP_ADDFUNCTIONWIDGET_H

#include "model/transform/DataFrameSpec.h"

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE

namespace Ui {
class AddFunctionWidget;
}

QT_END_NAMESPACE

namespace dtp {

/**
 * expression editor for the "add" function: pick an output field, then build
 * "out.field = token token ..." from input fields, constants, operators and functions.
 */
class AddFunctionWidget : public QWidget {
    Q_OBJECT
    std::unique_ptr<Ui::AddFunctionWidget> _ui;
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    AddFunctionWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~AddFunctionWidget() override;

    AddFunctionWidget(const AddFunctionWidget&) = delete;
    AddFunctionWidget& operator=(const AddFunctionWidget&) = delete;
    AddFunctionWidget(AddFunctionWidget&&) = delete;
    AddFunctionWidget& operator=(AddFunctionWidget&&) = delete;

   private:
    void populateFieldCombos() const;
    void connectOperatorButtons();
    void onOutputFieldChanged(int index) const;
    void onInputFieldActivated(int index) const;
    void onAddConstant() const;
};
}  // namespace dtp

#endif  // DTP_ADDFUNCTIONWIDGET_H
