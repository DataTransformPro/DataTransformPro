#ifndef DTP_MAPSTEPDIALOG_H
#define DTP_MAPSTEPDIALOG_H

#include "model/UserPreferenceList.h"
#include "model/transform/MapStep.h"

#include <QDialog>
#include <QLine>
#include <QPoint>
#include <QRegion>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class QLabel;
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

// a function between input fields and one output field. drawn as a box in functionFrame, with lines joining it
struct FunctionBox {
    std::vector<QListWidgetItem*> inputs;
    QListWidgetItem* output = nullptr;
    std::unique_ptr<QLabel> label;  // child of functionFrame
};

class MapStepDialog : public QDialog {
    Q_OBJECT
    MapStepPtr _mapStep;
    UserPreferenceListPtr _userPreferenceList;
    DataFrameSpec _input;
    DataFrameSpec _output;
    Ui::MapStepDialog* _ui;
    std::unique_ptr<QWidget> _overlay;  // transparent widget on top of the dialog that draws the links
    std::vector<FieldLink> _links;  // one per single mapping, with or without a function
    std::vector<FunctionBox> _functionBoxes;  // one per function, concat and formula

    // drag state
    QListWidget* _dragList = nullptr;
    QListWidgetItem* _dragItem = nullptr;
    QPoint _dragStart;    // viewport coordinates of the mouse press
    QPoint _dragCurrent;  // dialog coordinates of the cursor
    bool _dragging = false;

   public:
    // mapStep: mappings to show and change. if null, the dialog starts with an empty map step
    MapStepDialog(const DataFrameSpec& input, const DataFrameSpec& output, MapStepPtr mapStep, UserPreferenceListPtr userPreferenceList,
                  QWidget* parent = nullptr);
    ~MapStepDialog() override;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

   private:
    bool createMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) const;
    void removeMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) const;
    void fitListWidths() const;
    void paintLinks(QPainter& painter) const;
    QRegion linkClipRegion() const;
    // lines (dialog coordinates) of a link: through its function box if it has one. empty if scrolled out of view
    std::vector<QLine> linkLines(const FieldLink& link) const;
    // lines (dialog coordinates) from the box's visible inputs to the box, and from the box to its output
    std::vector<QLine> boxLines(const FunctionBox& box) const;
    const FunctionBox* boxFor(const QListWidgetItem* output) const;
    QListWidgetItem* inputItem(const Id& fieldId) const;
    // input may be null (a box with no visible input). rebuilds the links if the user saves a transform
    void openFunctionDialog(const QListWidgetItem* input, const QListWidgetItem* output);
    void addFunctionBox(std::vector<QListWidgetItem*> inputs, QListWidgetItem* output, const QString& name);
    // move each function box next to its output field, then repaint the links
    void updateLinks() const;
    void updateBoxSelection();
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
