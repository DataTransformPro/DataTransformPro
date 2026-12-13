
#ifndef DTP_TRANSFORMBUILDTAB_H
#define DTP_TRANSFORMBUILDTAB_H

#include "model/transform/Transform.h"

#include <QFrame>

QT_BEGIN_NAMESPACE

namespace Ui {
class TransformBuildTab;
}

QT_END_NAMESPACE

namespace dtp {

class TransformQtModel;

/**
 * design and build a single transform
 */
class TransformBuildTab : public QFrame {
    Q_OBJECT
    TransformPtr _transform;
    Ui::TransformBuildTab* _ui;

   public:
    explicit TransformBuildTab(QWidget* parent = nullptr);
    ~TransformBuildTab() override;

    // shows the steps of transform. Does not take ownership of model, which must outlive this tab
    void setTransform(const TransformPtr& transform, TransformQtModel* model);

   private slots:
    // a row in the transform view was double-clicked. Opens the step for that row
    void onStepDoubleClicked(const QModelIndex& index) const;

   private:
    void initStepList();

    void initTransformView();
};
}  // namespace dtp

#endif  // DTP_TRANSFORMBUILDTAB_H
