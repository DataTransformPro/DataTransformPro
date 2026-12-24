// You may need to build the project (run Qt uic code generator) to get "ui_ReorderStepDialog.h" resolved

#include "ReorderStepDialog.h"
#include "ui_ReorderStepDialog.h"
#include "widget/FieldIcon.h"

#include <QDropEvent>
#include <QPainter>
#include <QProxyStyle>

#include <algorithm>
#include <vector>

namespace dtp {
namespace {
// each list item stores the position of its input field
constexpr int InputPositionRole = Qt::UserRole;

int inputPosition(const QListWidgetItem* item) {
    return item->data(InputPositionRole).toInt();
}

// draws the drop indicator of a list as a thin line between two items
class DropLineStyle : public QProxyStyle {
   public:
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget) const override {
        if (element != PE_IndicatorItemViewItemDrop) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
        }
        // a rectangle (not a line) is a drop on an item or on the viewport: do not draw it
        if (option->rect.height() > 0) {
            return;
        }
        const QPalette& palette = widget != nullptr ? widget->palette() : option->palette;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setPen(QPen(palette.color(QPalette::Highlight), 2));
        painter->drawLine(option->rect.left(), option->rect.top(), option->rect.right(), option->rect.top());
        painter->restore();
    }
};
}  // namespace

/**
 * the input list shows the input fields not in the output, the output list shows the output fields in output order
 */
ReorderStepDialog::ReorderStepDialog(ReorderStepPtr reorderStep, UserPreferenceListPtr userPreferenceList, QWidget* parent)
    : QDialog(parent), _reorderStep(std::move(reorderStep)), _userPreferenceList(std::move(userPreferenceList)), _ui(new Ui::ReorderStepDialog) {
    _ui->setupUi(this);
    _ui->inputFields->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _ui->outputFields->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _ui->inputFields->setIconSize(fieldIconSize);
    _ui->outputFields->setIconSize(fieldIconSize);

    _ui->inputFields->setObjectName("fieldList");
    _ui->outputFields->setObjectName("fieldList");

    connect(_ui->allRightButton, &QPushButton::clicked, this, [this] { moveAllRight(); });
    connect(_ui->allLeftButton, &QPushButton::clicked, this, [this] { moveAllLeft(); });
    connect(_ui->singleRightButton, &QPushButton::clicked, this, [this] { moveSelectedRight(-1); });
    connect(_ui->singleLeftButton, &QPushButton::clicked, this, [this] { moveSelectedLeft(); });
    initializeDragAndDrop();
    initializeFields();
}

ReorderStepDialog::~ReorderStepDialog() {
    delete _ui;
}

void ReorderStepDialog::accept() {
    applyOrder();
    QDialog::accept();
}

/**
 * A drag moves fields between the lists, so a field is never in both lists. The output list
 * reorders by drag and drop. The input list does not reorder: the event filter puts a dropped field
 * back at its input field position.
 */
void ReorderStepDialog::initializeDragAndDrop() {
    for (QListWidget* list : {_ui->inputFields, _ui->outputFields}) {
        list->setDragEnabled(true);
        list->setAcceptDrops(true);
        list->setDragDropMode(QAbstractItemView::DragDrop);
        list->setDefaultDropAction(Qt::MoveAction);
        list->viewport()->installEventFilter(this);
    }
    _ui->inputFields->setDropIndicatorShown(false);
    _ui->outputFields->setDropIndicatorShown(true);

    // the dialog owns the style, as QWidget::setStyle does not take ownership
    auto* style = new DropLineStyle();
    style->setParent(this);
    _ui->outputFields->setStyle(style);
}

bool ReorderStepDialog::eventFilter(QObject* watched, QEvent* event) {
    const QEvent::Type type = event->type();
    if (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop) {
        return QDialog::eventFilter(watched, event);
    }
    auto* dropEvent = static_cast<QDropEvent*>(event);

    if (watched == _ui->outputFields->viewport()) {
        // a copy (e.g. with the option key held) would duplicate the field
        dropEvent->setDropAction(Qt::MoveAction);
        if (type != QEvent::Drop || dropEvent->source() != _ui->inputFields) {
            return QDialog::eventFilter(watched, event);
        }
        // the dialog moves the fields, so a copy from the input list cannot leave a duplicate
        moveSelectedRight(outputDropRow(dropEvent->position().toPoint()));
        // the fields are already moved, so the input list must not remove the selected items again
        dropEvent->setDropAction(Qt::CopyAction);
        dropEvent->accept();
        return true;
    }
    if (watched != _ui->inputFields->viewport()) {
        return QDialog::eventFilter(watched, event);
    }

    // the input list only accepts fields from the output list
    if (dropEvent->source() != _ui->outputFields) {
        dropEvent->ignore();
        return true;
    }
    if (type == QEvent::Drop) {
        // the dragged fields are the selected output fields
        moveSelectedLeft();
        // the fields are already moved, so the output list must not remove the selected items again
        dropEvent->setDropAction(Qt::CopyAction);
    } else {
        dropEvent->setDropAction(Qt::MoveAction);
    }
    dropEvent->accept();
    return true;
}

/**
 * the output list shows the saved output fields in output order. The input list shows the other input fields
 */
void ReorderStepDialog::initializeFields() const {
    if (_reorderStep == nullptr) {
        return;
    }
    const size32 inputCount = _reorderStep->inputSize();
    const std::vector<size32>& order = _reorderStep->inputPositions();
    std::vector<bool> used(inputCount, false);

    for (size32 i = 0; i < order.size(); i++) {
        if (order[i] >= inputCount) {
            continue;
        }
        used[order[i]] = true;
        const FieldSpecPtr& field = _reorderStep->outputField(i);
        auto* item = new QListWidgetItem(fieldIcon(field->type()), QString::fromStdString(field->name()));
        item->setData(InputPositionRole, static_cast<int>(order[i]));
        _ui->outputFields->addItem(item);
    }

    for (size32 i = 0; i < inputCount; i++) {
        if (used[i]) {
            continue;
        }
        const FieldSpecPtr& field = _reorderStep->inputField(i);
        auto* item = new QListWidgetItem(fieldIcon(field->type()), QString::fromStdString(field->name()));
        item->setData(InputPositionRole, static_cast<int>(i));
        _ui->inputFields->addItem(item);
    }
}

void ReorderStepDialog::moveAllRight() const {
    while (_ui->inputFields->count() > 0) {
        _ui->outputFields->addItem(_ui->inputFields->takeItem(0));
    }
}

void ReorderStepDialog::moveAllLeft() const {
    while (_ui->outputFields->count() > 0) {
        insertInputItem(_ui->outputFields->takeItem(0));
    }
}

/**
 * inserts the selected input fields in the output at row (-1 appends), in input field order
 */
void ReorderStepDialog::moveSelectedRight(int row) const {
    QList<QListWidgetItem*> selected = _ui->inputFields->selectedItems();
    std::ranges::sort(selected, {}, inputPosition);
    if (row < 0 || row > _ui->outputFields->count()) {
        row = _ui->outputFields->count();
    }
    for (QListWidgetItem* item : selected) {
        _ui->outputFields->insertItem(row++, _ui->inputFields->takeItem(_ui->inputFields->row(item)));
    }
}

/**
 * the output row for a drop at the viewport point: the drop line is above or below the item under the point
 */
int ReorderStepDialog::outputDropRow(const QPoint& point) const {
    const QModelIndex index = _ui->outputFields->indexAt(point);
    if (!index.isValid()) {
        return _ui->outputFields->count();
    }
    const QRect rect = _ui->outputFields->visualRect(index);
    return point.y() < rect.center().y() ? index.row() : index.row() + 1;
}

void ReorderStepDialog::moveSelectedLeft() const {
    for (QListWidgetItem* item : _ui->outputFields->selectedItems()) {
        insertInputItem(_ui->outputFields->takeItem(_ui->outputFields->row(item)));
    }
}

void ReorderStepDialog::insertInputItem(QListWidgetItem* item) const {
    if (item == nullptr) {
        return;
    }
    item->setSelected(false);
    const int position = inputPosition(item);
    int row = 0;
    while (row < _ui->inputFields->count() && inputPosition(_ui->inputFields->item(row)) < position) {
        row++;
    }
    _ui->inputFields->insertItem(row, item);
}

/**
 * ReorderStep::addOutputField maps a new output field to the input at the same position, so the
 * step first gets one output field per input field, then moves the listed fields to the front,
 * then removes the fields that are not listed. Existing output fields are kept, so their ids do not change.
 */
void ReorderStepDialog::applyOrder() const {
    if (_reorderStep == nullptr) {
        return;
    }
    const size32 inputCount = _reorderStep->inputSize();
    const std::vector<size32>& order = _reorderStep->inputPositions();

    // output field for each input position
    std::vector<FieldSpecPtr> fields(inputCount);
    for (size32 i = 0; i < order.size(); i++) {
        if (order[i] < inputCount && fields[order[i]] == nullptr) {
            fields[order[i]] = _reorderStep->outputField(i);
        }
    }
    for (size32 i = 0; i < inputCount; i++) {
        if (fields[i] == nullptr) {
            fields[i] = _reorderStep->inputField(i);
        }
    }

    _reorderStep->clearOutputFields();
    for (const FieldSpecPtr& field : fields) {
        _reorderStep->addOutputField(field);
    }

    const auto outputCount = static_cast<size32>(_ui->outputFields->count());
    for (size32 row = 0; row < outputCount; row++) {
        const auto position = static_cast<size32>(inputPosition(_ui->outputFields->item(static_cast<int>(row))));
        _reorderStep->moveField(fields[position]->id(), row);
    }
    while (_reorderStep->outputSize() > outputCount) {
        // copy, as the id belongs to the field being removed
        const Id id = _reorderStep->outputField(outputCount)->id();
        _reorderStep->removeOutputField(id);
    }
}
}  // namespace dtp
