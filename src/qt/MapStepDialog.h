#ifndef DTP_MAPSTEPDIALOG_H
#define DTP_MAPSTEPDIALOG_H

#include "model/transform/MapStep.h"

#include <QDialog>
#include <QLine>
#include <QPoint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class QListWidget;
class QListWidgetItem;
class QPainter;

QT_BEGIN_NAMESPACE

namespace Ui {
class MapStepDialog;
}

QT_END_NAMESPACE

namespace {
// first = input field item, second = output field item
using FieldLink = std::pair<QListWidgetItem*, QListWidgetItem*>;
}  // namespace

namespace dtp {

class MapStepDialog : public QDialog {
    Q_OBJECT
    MapStepPtr _mapStep;
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::MapStepDialog* _ui;
    std::unique_ptr<QWidget> _overlay;  // transparent widget on top of the dialog that draws the links
    std::vector<FieldLink> _links;

    // drag state
    QListWidget* _dragList = nullptr;
    QListWidgetItem* _dragItem = nullptr;
    QPoint _dragStart;    // viewport coordinates of the mouse press
    QPoint _dragCurrent;  // dialog coordinates of the cursor
    bool _dragging = false;

   public:
    explicit MapStepDialog(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent = nullptr);
    ~MapStepDialog() override;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

   private:
    bool createMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField);
    void removeMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField);
    void fitListWidths() const;
    void paintLinks(QPainter& painter) const;
    std::optional<QLine> linkLine(const FieldLink& link) const;
    std::optional<FieldLink> linkAt(const QPoint& pos) const;
    void deleteLink(const FieldLink& link);
    // replace _links with one link per single mapping in _mapStep, then repaint
    void rebuildLinks();
    QListWidget* listForViewport(const QObject* viewport) const;
    QPoint anchorPoint(const QListWidget* list, const QListWidgetItem* item) const;
    void finishDrag(const QPoint& globalPos);
    void resetDrag();

    void initializeFields(const DataFrameSpec& input, const DataFrameSpec& output) const;
};
}  // namespace dtp

#endif  // DTP_MAPSTEPDIALOG_H
