
#ifndef DTP_REPLACEWIDGET_H
#define DTP_REPLACEWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

QT_BEGIN_NAMESPACE

namespace Ui {
class ReplaceWidget;
}

QT_END_NAMESPACE

namespace dtp {
class ReplaceWidget : public TransformWidget {
    Q_OBJECT
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::ReplaceWidget* _ui;
    bool _replaceAll = true;
    bool _useRegex = false;

   public:
    explicit ReplaceWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent = nullptr);
    ~ReplaceWidget() override;

   public slots:
    void save();
    void cancel();
    void runTest();
    void setReplaceAll(Qt::CheckState replaceAll);
    void setUseRegex(Qt::CheckState useRegex);
};
}  // namespace dtp

#endif  // DTP_REPLACEWIDGET_H
