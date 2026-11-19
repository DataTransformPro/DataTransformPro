
#ifndef DTP_UNARYFUNCTIONWIDGET_H
#define DTP_UNARYFUNCTIONWIDGET_H

#include "model/transform/DataFrameSpec.h"

#include <QWidget>

QT_BEGIN_NAMESPACE

namespace Ui {
class UnaryFunctionWidget;
}

QT_END_NAMESPACE

namespace dtp {

class UnaryFunctionWidget : public QWidget {
    Q_OBJECT
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::UnaryFunctionWidget* _ui;

   public:
    explicit UnaryFunctionWidget(const QString& function, const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~UnaryFunctionWidget() override;

    QString functionName();

   public slots:
    void setFunction(int index);
    void save();
    void cancel();
    void populateFieldWidgets() const;
};
}  // namespace dtp

#endif  // DTP_UNARYFUNCTIONWIDGET_H
