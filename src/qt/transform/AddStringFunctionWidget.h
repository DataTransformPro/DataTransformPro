#ifndef DTP_ADDSTRINGFUNCTIONWIDGET_H
#define DTP_ADDSTRINGFUNCTIONWIDGET_H

#include "model/transform/DataFrameSpec.h"

#include <QWidget>

#include <memory>

QT_BEGIN_NAMESPACE

namespace Ui {
class AddStringFunctionWidget;
}

QT_END_NAMESPACE

namespace dtp {

class AddStringFunctionWidget : public QWidget {
    Q_OBJECT
    std::unique_ptr<Ui::AddStringFunctionWidget> _ui;
    DataFrameSpec _input;
    DataFrameSpec _output;

   public:
    explicit AddStringFunctionWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~AddStringFunctionWidget() override;

    AddStringFunctionWidget(const AddStringFunctionWidget&) = delete;
    AddStringFunctionWidget& operator=(const AddStringFunctionWidget&) = delete;
    AddStringFunctionWidget(AddStringFunctionWidget&&) = delete;
    AddStringFunctionWidget& operator=(AddStringFunctionWidget&&) = delete;

   private:
    void populateFieldWidgets() const;
};
}  // namespace dtp

#endif  // DTP_ADDSTRINGFUNCTIONWIDGET_H
