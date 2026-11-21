
#ifndef DTP_CONCATWIDGET_H
#define DTP_CONCATWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

QT_BEGIN_NAMESPACE

namespace Ui {
class ConcatWidget;
}

QT_END_NAMESPACE

namespace dtp {

class ConcatWidget : public QWidget, public TransformWidget {
    Q_OBJECT
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::ConcatWidget* _ui;
   public:
    explicit ConcatWidget(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~ConcatWidget() override;

   public slots:
    void save();
    void cancel();

   private:
    void populateFieldWidgets() const;
};
}  // namespace dtp

#endif  // DTP_CONCATWIDGET_H
