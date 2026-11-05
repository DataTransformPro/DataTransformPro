
// You may need to build the project (run Qt uic code generator) to get "ui_TransformBuildTab.h" resolved

#include "TransformBuildTab.h"
#include "ui_TransformBuildTab.h"
#include "model/transform/ReorderStep.h"
#include "qt/model/TransformQtModel.h"

#include <QListWidget>

namespace {
const QString REORDER_STEP = "Reorder Fields";
const QString TRANSFORM_STEP = "Transform Values";

}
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
    steps->addItem(REORDER_STEP);
    steps->addItem(TRANSFORM_STEP);
}

void TransformBuildTab::initTransformView() {
}

}  // namespace dtp
