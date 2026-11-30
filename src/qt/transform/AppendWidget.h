
#ifndef DTP_APPENDWIDGET_H
#define DTP_APPENDWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

QT_BEGIN_NAMESPACE

namespace Ui {
class AppendWidget;
}

QT_END_NAMESPACE

namespace dtp {


enum class AppendMode {
    Prepend,
    Append
};

class AppendWidget : public TransformWidget {
    Q_OBJECT
    Ui::AppendWidget* _ui;
    DataFrameSpec _input;
    DataFrameSpec _output;
    QString _value;  // append or prepend
    AppendMode _mode;

   public:
    explicit AppendWidget(AppendMode mode, const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent = nullptr);
    ~AppendWidget() override;

    public slots:
    void setValue();
    void save();
    void cancel();

   private:
    void populateFieldWidgets() const;
};
}  // namespace dtp

#endif  // DTP_APPENDWIDGET_H
