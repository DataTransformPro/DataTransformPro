
// You may need to build the project (run Qt uic code generator) to get "ui_TransformBuildTab.h" resolved

#include "TransformBuildTab.h"
#include "ui_TransformBuildTab.h"
#include "model/transform/ReorderStep.h"
#include "qt/model/TransformQtModel.h"

#include <QListWidget>
#include <QTableView>
#include <iostream>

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
    steps->addItem(MAP_STEP);
    steps->addItem(REORDER_STEP);
    steps->addItem(TRANSFORM_STEP);
}

void TransformBuildTab::initTransformView() {
    QTableView* view = _ui->transformView;
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    // a double-click opens a dialog, never an in-place editor
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(view, &QAbstractItemView::doubleClicked, this, &TransformBuildTab::onStepDoubleClicked);
}

void TransformBuildTab::onStepDoubleClicked(const QModelIndex& index) const {
    if (!index.isValid()) {
        return;
    }
    const int row = index.row();
    QItemSelectionModel* model = _ui->transformView->selectionModel();
    if (model && model->hasSelection()) {
        QModelIndexList sel = model->selectedRows();
        if (!sel.isEmpty()) {
            const QModelIndex selected = sel.first();
            const FunctionStepPtr step = _transform->step(selected.row());
        }
    }
}

}  // namespace dtp
