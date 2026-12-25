
// You may need to build the project (run Qt uic code generator) to get "ui_TransformBuildTab.h" resolved

#include "TransformBuildTab.h"
#include "ui_TransformBuildTab.h"
#include "MapStepDialog.h"
#include "ReorderStepDialog.h"
#include "model/transform/MapStep.h"
#include "model/transform/ReorderStep.h"
#include "qt/model/TransformQtModel.h"

#include <QListWidget>
#include <QTableView>

namespace dtp {
TransformBuildTab::TransformBuildTab(QWidget* parent) : QFrame(parent), _ui(new Ui::TransformBuildTab) {
    _ui->setupUi(this);
    initStepList();
    initTransformView();

    // for now, both buttons only close the window. A tab has no window of its own
    connect(_ui->saveButton, &QPushButton::clicked, this, [this] { window()->close(); });
    connect(_ui->cancelButton, &QPushButton::clicked, this, [this] { window()->close(); });

    setWindowIcon(QIcon(":/image/pencil.png"));
}

TransformBuildTab::~TransformBuildTab() {
    delete _ui;
}

void TransformBuildTab::setTransform(const TransformPtr& transform, TransformQtModel* model) {
    if (!transform) {
        return;
    }
    _transform = transform;
    _ui->transformName->setText(QString("Transform: %1").arg(QString::fromStdString(transform->name())));
    _ui->transformView->setModel(model);

}

void TransformBuildTab::initStepList() {
  QListWidget* steps = _ui->stepList;
    steps->addItem(QString::fromUtf8(MAP_STEP));
    steps->addItem(QString::fromUtf8(REORDER_STEP));
}

void TransformBuildTab::initTransformView() {
    QTableView* view = _ui->transformView;
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    // a double-click opens a dialog, never an in-place editor
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(view, &QAbstractItemView::doubleClicked, this, &TransformBuildTab::onStepDoubleClicked);
}

void TransformBuildTab::onStepDoubleClicked(const QModelIndex& index) const {
    if (!index.isValid() || !_transform) {
        return;
    }
    const TransformStepPtr step = _transform->step(index.row());
    if (!step) {
        return;
    }
    switch (step->type()) {
        case StepType::START:
            // no dialog edits a StartStep yet
            return;
        case StepType::VARIABLE:
            // no dialog edits a VariableStep yet
            return;
        case StepType::MAP: {
            const MapStepPtr mapStep = std::dynamic_pointer_cast<MapStep>(step);
            if (!mapStep) {
                return;
            }
            MapStepDialog dialog(mapStep->inputFields(), mapStep->outputFields(), mapStep, _transform->pipeline()->userPreferenceList(), window());
            dialog.exec();
            return;
        }
        case StepType::REORDER: {
            const ReorderStepPtr reorderStep = std::dynamic_pointer_cast<ReorderStep>(step);
            if (!reorderStep) {
                return;
            }
            ReorderStepDialog dialog(reorderStep, _transform->pipeline()->userPreferenceList(), window());
            dialog.exec();
            return;
        }
    }
}

}  // namespace dtp
