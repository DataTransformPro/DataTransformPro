#ifndef DTP_MAPSTEPDIALOG_H
#define DTP_MAPSTEPDIALOG_H

#include <QDialog>
#include <QPoint>
#include <memory>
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

namespace dtp {

class MapStepDialog : public QDialog {
    Q_OBJECT

   public:
    explicit MapStepDialog(QWidget* parent = nullptr);
    ~MapStepDialog() override;

    void testSetup();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

   private:
    // first = input field item, second = output field item
    using FieldLink = std::pair<QListWidgetItem*, QListWidgetItem*>;

    void createMapping(QListWidgetItem* inputField, QListWidgetItem* outputField);
    void fitListWidths();
    void paintLinks(QPainter& painter) const;
    [[nodiscard]] QListWidget* listForViewport(const QObject* viewport) const;
    [[nodiscard]] QPoint anchorPoint(const QListWidget* list, const QListWidgetItem* item) const;
    void finishDrag(const QPoint& globalPos);
    void resetDrag();

    Ui::MapStepDialog* _ui;
    std::unique_ptr<QWidget> _overlay;  // transparent widget on top of the dialog that draws the links
    std::vector<FieldLink> _links;

    // drag state
    QListWidget* _dragList = nullptr;
    QListWidgetItem* _dragItem = nullptr;
    QPoint _dragStart;    // viewport coordinates of the mouse press
    QPoint _dragCurrent;  // dialog coordinates of the cursor
    bool _dragging = false;
};
}  // namespace dtp

#endif  // DTP_MAPSTEPDIALOG_H
