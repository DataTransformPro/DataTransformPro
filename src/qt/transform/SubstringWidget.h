#ifndef DTP_SUBSTRINGWIDGET_H
#define DTP_SUBSTRINGWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

QT_BEGIN_NAMESPACE

namespace Ui {
class SubstringWidget;
}

QT_END_NAMESPACE

namespace dtp {
class SubstringWidget : public TransformWidget {
    Q_OBJECT
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::SubstringWidget* _ui;

   public:
    explicit SubstringWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent = nullptr);
    ~SubstringWidget() override;

   public slots:
    void save();
    void cancel();
    void runTest();
};
}  // namespace dtp

#endif  // DTP_SUBSTRINGWIDGET_H
