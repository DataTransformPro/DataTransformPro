// You may need to build the project (run Qt uic code generator) to get "ui_MapStepDialog.h" resolved

#include "MapStepDialog.h"

#include "FunctionDialog.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <algorithm>
#include <functional>
#include "ui_MapStepDialog.h"
#include "widget/DialogHelper.h"

#include <iostream>

namespace dtp {

namespace {

constexpr int linkWidth = 4;
// a right click this many pixels or less from the centre of a link selects it
constexpr double linkHitDistance = linkWidth / 2.0 + 1.0;

double distanceToSegment(const QPointF& point, const QLineF& line) {
    const QPointF direction = line.p2() - line.p1();
    const double lengthSquared = QPointF::dotProduct(direction, direction);
    if (lengthSquared == 0.0) {
        return QLineF(point, line.p1()).length();
    }
    const double t = std::clamp(QPointF::dotProduct(point - line.p1(), direction) / lengthSquared, 0.0, 1.0);
    return QLineF(point, line.p1() + t * direction).length();
}

/**
 * Transparent widget that covers the whole dialog. Mouse events pass through it.
 * Painting is delegated to the owning dialog.
 */
class LinkOverlay : public QWidget {
   public:
    LinkOverlay(QWidget* parent, std::function<void(QPainter&)> paintFn) : QWidget(parent), _paintFn(std::move(paintFn)) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
    }

   protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        _paintFn(painter);
    }

   private:
    std::function<void(QPainter&)> _paintFn;
};
}  // namespace

MapStepDialog::MapStepDialog(const DataFrameSpec& input, const DataFrameSpec& output, QWidget* parent) : QDialog(parent), _input(input), _output(output), _ui(new Ui::MapStepDialog) {
    _ui->setupUi(this);
    _mapStep = std::make_shared<MapStep>("Map", input, output);
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});

    // fields are linked by drawing a line, never by moving items between the 2 lists.
    for (QListWidget* list : {_ui->inputFields, _ui->outputFields}) {
        list->setDragDropMode(QAbstractItemView::NoDragDrop);
        list->setDragEnabled(false);
        list->setAcceptDrops(false);
        list->viewport()->installEventFilter(this);
        connect(list->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { _overlay->update(); });
    }

    _overlay = std::make_unique<LinkOverlay>(this, [this](QPainter& painter) { paintLinks(painter); });
    _overlay->setGeometry(rect());
    _overlay->raise();
    initializeFields(input, output);
}

void MapStepDialog::initializeFields(const DataFrameSpec& input, const DataFrameSpec& output) const {
    for (size32 i = 0; i < input.size(); i++) {
        QListWidgetItem* item = new QListWidgetItem();
        const FieldSpecPtr field = input.getField(i);
        // store field Id from dataframe in data
        item->setText(QString::fromStdString(field->name()));
        item->setData(Qt::UserRole, QString::fromStdString(field->id()));
        _ui->inputFields->addItem(item);
    }

    for (size32 i = 0; i < output.size(); i++) {
        QListWidgetItem* item = new QListWidgetItem();
        const FieldSpecPtr field = output.getField(i);
        // store field Id from dataframe in data
        item->setText(QString::fromStdString(field->name()));
        item->setData(Qt::UserRole, QString::fromStdString(field->id()));
        _ui->outputFields->addItem(item);
    }
    fitListWidths();
}

/**
 * Make each field list only as wide as its longest field, plus 20 pixels.
 * Call this after the fields are added.
 */
void MapStepDialog::fitListWidths() const {
    constexpr int extraWidth = 20;
    for (QListWidget* list : {_ui->inputFields, _ui->outputFields}) {
        const int width = list->sizeHintForColumn(0) + 2 * list->frameWidth() + extraWidth;
        list->setFixedWidth(width);
    }
    _overlay->update();
}

MapStepDialog::~MapStepDialog() {
    // overlay paints from _ui, so remove it first
    _overlay.reset();
    delete _ui;
}

void MapStepDialog::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    if (!_overlay) {
        return;
    }
    _overlay->setGeometry(rect());
    _overlay->raise();
}

QListWidget* MapStepDialog::listForViewport(const QObject* viewport) const {
    if (viewport == _ui->inputFields->viewport()) {
        return _ui->inputFields;
    }
    if (viewport == _ui->outputFields->viewport()) {
        return _ui->outputFields;
    }
    return nullptr;
}

/**
 * Point (in dialog coordinates) where a line attaches to an item:
 * right edge for input fields, left edge for output fields.
 */
QPoint MapStepDialog::anchorPoint(const QListWidget* list, const QListWidgetItem* item) const {
    const QRect itemRect = list->visualItemRect(item);
    const int x = (list == _ui->inputFields) ? itemRect.right() : itemRect.left();
    const QPoint viewportPoint(x, itemRect.center().y());
    return list->viewport()->mapTo(this, viewportPoint);
}

bool MapStepDialog::eventFilter(QObject* watched, QEvent* event) {
    QListWidget* list = listForViewport(watched);
    if (list == nullptr) {
        return QDialog::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::MouseButtonPress: {
            const auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() != Qt::LeftButton) {
                break;
            }
            resetDrag();
            _dragItem = list->itemAt(mouseEvent->position().toPoint());
            if (_dragItem != nullptr) {
                _dragList = list;
                _dragStart = mouseEvent->position().toPoint();
            }
            break;
        }
        case QEvent::MouseMove: {
            const auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (_dragItem == nullptr || !(mouseEvent->buttons() & Qt::LeftButton)) {
                break;
            }
            const QPoint pos = mouseEvent->position().toPoint();
            if (!_dragging && (pos - _dragStart).manhattanLength() < QApplication::startDragDistance()) {
                break;
            }
            _dragging = true;
            _dragCurrent = list->viewport()->mapTo(this, pos);
            _overlay->update();
            return true;  // stop the list from extending its selection while drawing
        }
        case QEvent::MouseButtonRelease: {
            const auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() != Qt::LeftButton || !_dragging) {
                resetDrag();
                break;
            }
            finishDrag(mouseEvent->globalPosition().toPoint());
            return true;
        }
        default:
            break;
    }
    return QDialog::eventFilter(watched, event);
}

void MapStepDialog::finishDrag(const QPoint& globalPos) {
    QListWidget* targetList = (_dragList == _ui->inputFields) ? _ui->outputFields : _ui->inputFields;
    const QPoint targetPos = targetList->viewport()->mapFromGlobal(globalPos);

    QListWidgetItem* targetItem = nullptr;
    if (targetList->viewport()->rect().contains(targetPos)) {
        targetItem = targetList->itemAt(targetPos);
    }

    QListWidgetItem* sourceItem = _dragItem;
    const bool fromInput = (_dragList == _ui->inputFields);
    resetDrag();

    if (targetItem == nullptr) {
        return;
    }

    const FieldLink link = fromInput ? FieldLink{sourceItem, targetItem} : FieldLink{targetItem, sourceItem};
    // list rows are in field order (initializeFields), the same as map step positions
    const auto src = static_cast<size32>(_ui->inputFields->row(link.first));
    const auto dest = static_cast<size32>(_ui->outputFields->row(link.second));
    const std::vector<size32> outputs = _mapStep->mappingsFor(src);
    if (std::ranges::find(outputs, dest) != outputs.end()) {
        // linking already linked fields again removes the link
        removeMapping(link.first, link.second);
    } else {
        // the user changed their mind: the new link replaces the mappings to the output, if they agree
        if (_mapStep->isOutputMapped(dest)) {
            if (!dialog::askReplaceMapping(this, link.second->text())) {
                return;
            }
            _mapStep->removeOutputMappings(dest);
        }
        createMapping(link.first, link.second);
    }
    rebuildLinks();
}

void MapStepDialog::resetDrag() {
    const bool wasDragging = _dragging;
    _dragList = nullptr;
    _dragItem = nullptr;
    _dragging = false;
    if (wasDragging && _overlay) {
        _overlay->update();
    }
}

/**
 * Line (in dialog coordinates) drawn for a link.
 *
 * @return empty if one of the link's fields is scrolled out of view
 */
std::optional<QLine> MapStepDialog::linkLine(const FieldLink& link) const {
    const QRect inputArea(_ui->inputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->inputFields->viewport()->size());
    const QRect outputArea(_ui->outputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->outputFields->viewport()->size());

    const QPoint from = anchorPoint(_ui->inputFields, link.first);
    const QPoint to = anchorPoint(_ui->outputFields, link.second);
    if (!inputArea.contains(from) || !outputArea.contains(to)) {
        return std::nullopt;
    }
    return QLine(from, to);
}

/**
 * Visible link nearest to pos (dialog coordinates).
 *
 * @return empty if no visible link is within linkHitDistance of pos
 */
std::optional<FieldLink> MapStepDialog::linkAt(const QPoint& pos) const {
    std::optional<FieldLink> nearest;
    double nearestDistance = linkHitDistance;
    for (const FieldLink& link : _links) {
        const std::optional<QLine> line = linkLine(link);
        if (!line) {
            continue;
        }
        const double distance = distanceToSegment(QPointF(pos), QLineF(*line));
        if (distance <= nearestDistance) {
            nearest = link;
            nearestDistance = distance;
        }
    }
    return nearest;
}

void MapStepDialog::deleteLink(const FieldLink& link) {
    removeMapping(link.first, link.second);
    std::erase(_links, link);
    _overlay->update();
}

/**
 * Right click on a link (or 1 pixel next to it) shows a menu to delete the link or add a transform.
 * Right clicks in the field lists also come here, because the lists do not use them.
 */
void MapStepDialog::contextMenuEvent(QContextMenuEvent* event) {
    if (_dragging) {
        return;
    }
    const std::optional<FieldLink> link = linkAt(event->pos());
    if (!link) {
        QDialog::contextMenuEvent(event);
        return;
    }

    QMenu menu(this);
    const QAction* deleteAction = menu.addAction(tr("Delete mapping"));
    const QAction* addTransformAction = menu.addAction(tr("Add transform"));
    const QAction* chosen = menu.exec(event->globalPos());
    if (chosen == deleteAction) {
        deleteLink(*link);
    } else if (chosen == addTransformAction) {
        // field Ids are stored in Qt::UserRole by initializeFields()
        const Id inFieldId = link->first->data(Qt::UserRole).toString().toStdString();
        const Id outFieldId = link->second->data(Qt::UserRole).toString().toStdString();
        const FieldSpecPtr inField = _input.getField(inFieldId);
        const FieldSpecPtr outField = _output.getField(outFieldId);
        FunctionDialog fg(_input, _output, inField, outField, _mapStep, this);

        if (fg.exec()) {
            //_mapstep contains any updates
            _mapStep->debugPrint();
            // a transform can replace links (e.g. a concat replaces the links to its output field)
            rebuildLinks();
        }
    }
}

/**
 * one link per single mapping of the map step. Concats and formulas have no link.
 * list rows are in field order (initializeFields), the same as map step positions
 */
void MapStepDialog::rebuildLinks() {
    _links.clear();
    for (const SingleTransform& tf : _mapStep->mapping()) {
        QListWidgetItem* inputItem = _ui->inputFields->item(static_cast<int>(tf.inputPos));
        QListWidgetItem* outputItem = _ui->outputFields->item(static_cast<int>(tf.outputPos));
        if (inputItem == nullptr || outputItem == nullptr) {
            continue;
        }
        _links.emplace_back(inputItem, outputItem);
    }
    _overlay->update();
}

void MapStepDialog::paintLinks(QPainter& painter) const {
    painter.setPen(QPen(palette().color(QPalette::Highlight), linkWidth));
    for (const FieldLink& link : _links) {
        // skip links whose fields are scrolled out of view
        if (const std::optional<QLine> line = linkLine(link)) {
            painter.drawLine(*line);
        }
    }

    if (_dragging && _dragItem != nullptr) {
        painter.setPen(QPen(palette().color(QPalette::Highlight), 2, Qt::DashLine));
        painter.drawLine(anchorPoint(_dragList, _dragItem), _dragCurrent);
    }
}

/**
 * Create a mapping between an input field and an output field.
 *
 * @return false if the output field is already mapped (from this or another input field)
 */
bool MapStepDialog::createMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) {
    QString sourceField = inputField->text();
    QString destField = outputField->text();
    Id sourceId = inputField->data(Qt::UserRole).toString().toStdString();
    Id destId = outputField->data(Qt::UserRole).toString().toStdString();
    const bool created = _mapStep->map(sourceId, destId);
    std::cout << sourceId << " -> " << destId << std::endl;
    return created;
}

void MapStepDialog::removeMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) {
    const Id sourceId = inputField->data(Qt::UserRole).toString().toStdString();
    const Id destId = outputField->data(Qt::UserRole).toString().toStdString();
    _mapStep->removeMapping(_mapStep->inputFields().getPosition(sourceId), _mapStep->outputFields().getPosition(destId));
}
}  // namespace dtp
