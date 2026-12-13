#include <catch2/catch_test_macros.hpp>

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QListWidget>
#include <QMimeData>
#include <QTableView>
#include <memory>

#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "model/transform/MapStep.h"
#include "model/transform/ReorderStep.h"
#include "model/transform/Transform.h"
#include "qt/TransformBuildTab.h"
#include "qt/model/TransformQtModel.h"

using namespace dtp;

namespace {
TransformPtr smallTransform() {
    // nothing here calls execute(), so the output file is never written
    return std::make_shared<Transform>(loadSmallCsv(), std::filesystem::path(REPO_DIR) / "temp" / "transform_qt_model.csv");
}

// the same data a drag from a list widget carries
std::unique_ptr<QMimeData> dragData(const QString& stepName) {
    QListWidget list;
    list.addItem(stepName);
    return std::unique_ptr<QMimeData>(list.model()->mimeData({list.model()->index(0, 0)}));
}

// sends the events of a real drag to the view, at point
void dropOnView(QTableView* view, const QMimeData* data, const QPoint& point) {
    QWidget* target = view->viewport();
    QDragEnterEvent enter(point, Qt::CopyAction, data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target, &enter);
    REQUIRE(enter.isAccepted());

    QDragMoveEvent move(point, Qt::CopyAction, data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target, &move);
    REQUIRE(move.isAccepted());

    QDropEvent drop(QPointF(point), Qt::CopyAction, data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target, &drop);
    REQUIRE(drop.isAccepted());
}
}  // namespace

TEST_CASE("TransformQtModel - drop creates step of the dragged type", "[TransformQtModel]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const TransformPtr transform = smallTransform();
    TransformQtModel model(transform);

    const auto reorder = dragData(REORDER_STEP);
    const auto map = dragData(TRANSFORM_STEP);
    REQUIRE(model.dropMimeData(reorder.get(), Qt::CopyAction, -1, -1, QModelIndex()));
    REQUIRE(model.dropMimeData(map.get(), Qt::CopyAction, -1, -1, QModelIndex()));

    REQUIRE(2 == transform->size());
    REQUIRE(std::dynamic_pointer_cast<ReorderStep>(transform->step(0)));
    REQUIRE(std::dynamic_pointer_cast<MapStep>(transform->step(1)));
}

TEST_CASE("TransformQtModel - drop on a row still appends", "[TransformQtModel]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const TransformPtr transform = smallTransform();
    TransformQtModel model(transform);
    const auto reorder = dragData(REORDER_STEP);
    const auto map = dragData(TRANSFORM_STEP);

    REQUIRE(model.dropMimeData(reorder.get(), Qt::CopyAction, -1, -1, QModelIndex()));
    REQUIRE(model.dropMimeData(map.get(), Qt::CopyAction, 0, 0, QModelIndex()));

    REQUIRE(2 == model.rowCount(QModelIndex()));
    REQUIRE(model.index(1, 1).data().toString() == TRANSFORM_STEP);
}

TEST_CASE("TransformQtModel - rejects unknown step and move action", "[TransformQtModel]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const TransformPtr transform = smallTransform();
    TransformQtModel model(transform);

    const auto unknown = dragData("No Such Step");
    const auto reorder = dragData(REORDER_STEP);
    REQUIRE_FALSE(model.dropMimeData(unknown.get(), Qt::CopyAction, -1, -1, QModelIndex()));
    REQUIRE_FALSE(model.dropMimeData(reorder.get(), Qt::MoveAction, -1, -1, QModelIndex()));
    REQUIRE_FALSE(model.dropMimeData(nullptr, Qt::CopyAction, -1, -1, QModelIndex()));

    REQUIRE(0 == transform->size());
}

TEST_CASE("TransformBuildTab - drag from step list appends and shows", "[TransformQtModel]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const TransformPtr transform = smallTransform();
    transform->addStep(std::make_shared<ReorderStep>("first", makeDataFrameSpec(loadSmallCsv()), makeDataFrameSpec(loadSmallCsv())));
    TransformQtModel model(transform);
    TransformBuildTab tab;
    tab.setTransform(transform, &model);
    tab.resize(800, 600);
    tab.show();

    auto* steps = tab.findChild<QListWidget*>("stepList");
    auto* view = tab.findChild<QTableView*>("transformView");
    REQUIRE(steps);
    REQUIRE(view);
    REQUIRE(steps->defaultDropAction() == Qt::CopyAction);  // a move removes the item from the step list

    // step list rows: MAP_STEP, REORDER_STEP, TRANSFORM_STEP
    const QModelIndex source = steps->model()->index(2, 0);
    const std::unique_ptr<QMimeData> data(steps->model()->mimeData({source}));

    SECTION("on the empty area of the view") {
        dropOnView(view, data.get(), view->viewport()->rect().bottomRight() - QPoint(5, 5));
    }
    SECTION("on an existing row of the view") {
        dropOnView(view, data.get(), view->visualRect(model.index(0, 1)).center());
    }

    REQUIRE(2 == view->model()->rowCount());
    REQUIRE(view->model()->index(0, 1).data().toString() == "first");
    REQUIRE(view->model()->index(1, 1).data().toString() == TRANSFORM_STEP);
    REQUIRE(3 == steps->count());
}
