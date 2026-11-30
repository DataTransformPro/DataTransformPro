
#ifndef DTP_CONCATWIDGET_H
#define DTP_CONCATWIDGET_H

#include "model/transform/DataFrameSpec.h"
#include "qt/transform/TransformWidget.h"

#include <QWidget>

#include <vector>

QT_BEGIN_NAMESPACE

namespace Ui {
class ConcatWidget;
}

QT_END_NAMESPACE

namespace dtp {

class ConcatWidget : public TransformWidget {
    Q_OBJECT
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::ConcatWidget* _ui;
   public:
    explicit ConcatWidget(const DataFrameSpec& input, const DataFrameSpec& output, const FieldSpecPtr& inField, const FieldSpecPtr& outField,
                      const MapStepPtr& mapStep, QWidget* parent = nullptr);
    ~ConcatWidget() override;

   public slots:
    void save();
    void cancel();
    void runTest() const;

   private:
    void populateFieldWidgets() const;

    // rows of the selected input fields, in list order
    std::vector<int> selectedRows() const;

    void updatePreview() const;

    // one sample row per selected input field, above the Result row of Test It
    void updateSampleRows() const;
};
}  // namespace dtp

#endif  // DTP_CONCATWIDGET_H
