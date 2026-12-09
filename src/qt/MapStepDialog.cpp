// You may need to build the project (run Qt uic code generator) to get "ui_MapStepDialog.h" resolved

#include "MapStepDialog.h"

#include "FunctionDialog.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QTimer>
#include <algorithm>
#include <functional>
#include "transform/FunctionNames.h"
#include "ui_MapStepDialog.h"
#include "widget/DialogHelper.h"

#include <iostream>

namespace dtp {

namespace {

constexpr double linkWidth = 1.5;
// alpha of the link colour (window text colour), so links are grey, not black
constexpr int linkAlpha = 170;
// a right click this many pixels or less from the centre of a link selects it
constexpr double linkHitDistance = 3.0;
// radius of the small circle (port) drawn at each end of a link
constexpr int portRadius = 3;
// space between the end of an input field name and its port
constexpr int portGap = 3;
// size of the field type icons (image/field_*.png)
constexpr QSize fieldIconSize(20, 16);
// space between a function box and the sides of functionFrame
constexpr int boxMargin = 8;
// space between a function box's text and its left and right sides
constexpr int boxPadding = 12;
// margin-bottom of "QListWidget#fieldList::item" and "QLabel#functionBox" in the theme style sheets.
// visualItemRect() includes it, so the visible item is this much shorter than its rect
constexpr int fieldItemMargin = 4;
constexpr const char* formulaName = "formula";
constexpr const char* defaultFunctionName = "function";

// vertical centre of the visible part of a field row or function box (rect without its bottom margin)
int visibleCentreY(const QRect& rect) {
    return rect.top() + (rect.height() - fieldItemMargin) / 2;
}

// visible part of a field row or function box (rect without its bottom margin)
QRect visibleRect(const QRect& rect) {
    return rect.adjusted(0, 0, 0, -fieldItemMargin);
}

// icon for a field type. types without their own icon (category, date) use the text icon
QIcon fieldIcon(const ColumnType type) {
    switch (type) {
        case booleanColumn:
            return QIcon(":/image/field_boolean.png");
        case integerColumn:
            return QIcon(":/image/field_integer.png");
        case realColumn:
        case numericColumn:
            return QIcon(":/image/field_real.png");
        default:
            return QIcon(":/image/field_text.png");
    }
}

/**
 * x (viewport coordinates) of the end of an item's text. The style gives the text rect (after the icon and the
 * style sheet padding); the text starts one focus frame margin inside it, as QCommonStyle draws it.
 */
int textEnd(const QListWidget* list, const QListWidgetItem* item) {
    QStyleOptionViewItem option;
    option.initFrom(list);
    option.widget = list;
    option.rect = list->visualItemRect(item);
    option.text = item->text();
    option.icon = item->icon();
    option.font = list->font();
    option.decorationSize = list->iconSize();
    option.decorationPosition = QStyleOptionViewItem::Left;
    option.displayAlignment = Qt::AlignLeft | Qt::AlignVCenter;
    option.features = QStyleOptionViewItem::HasDisplay;
    if (!option.icon.isNull()) {
        option.features |= QStyleOptionViewItem::HasDecoration;
    }
    const QStyle* style = list->style();
    const QRect textRect = style->subElementRect(QStyle::SE_ItemViewItemText, &option, list);
    const int textMargin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, list) + 1;
    const int width = QFontMetrics(option.font).horizontalAdvance(option.text);
    // a long name is elided at the right side of the text rect
    return std::min(textRect.left() + textMargin + width, textRect.right());
}

// field Ids used by expression and its nested expressions, each Id once
void collectFieldIds(const FormulaExpression& expression, std::vector<Id>& ids) {
    for (const FormulaToken& token : expression.tokens()) {
        if (const auto* field = std::get_if<FieldToken>(&token)) {
            if (std::ranges::find(ids, field->id()) == ids.end()) {
                ids.push_back(field->id());
            }
        } else if (const auto* nested = std::get_if<FormulaExpression>(&token)) {
            collectFieldIds(*nested, ids);
        }
    }
}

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

MapStepDialog::MapStepDialog(const DataFrameSpec& input, const DataFrameSpec& output, MapStepPtr mapStep, QWidget* parent)
    : QDialog(parent), _mapStep(std::move(mapStep)), _input(input), _output(output), _ui(new Ui::MapStepDialog) {
    _ui->setupUi(this);
    if (_mapStep == nullptr) {
        _mapStep = std::make_shared<MapStep>("Map", input, output);
    }
    dialog::applyButtonFrameLayout(this, _ui->buttonFrame, {_ui->saveButton, _ui->cancelButton});

    // fields are linked by drawing a line, never by moving items between the 2 lists.
    for (QListWidget* list : {_ui->inputFields, _ui->outputFields}) {
        list->setDragDropMode(QAbstractItemView::NoDragDrop);
        list->setDragEnabled(false);
        list->setAcceptDrops(false);
        list->viewport()->installEventFilter(this);
        connect(list->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { updateLinks(); });
    }
    // a function box is selected when its output field is selected
    connect(_ui->outputFields, &QListWidget::itemSelectionChanged, this, [this] { updateBoxSelection(); });
    // custom css
    _ui->inputFields->setObjectName("fieldList");
    _ui->outputFields->setObjectName("fieldList");
    // function boxes are placed inside functionFrame, so they move when it is resized
    _ui->functionFrame->installEventFilter(this);

    _overlay = std::make_unique<LinkOverlay>(this, [this](QPainter& painter) { paintLinks(painter); });
    _overlay->setGeometry(rect());
    _overlay->raise();
    initializeFields(input, output);
    rebuildLinks();
}

void MapStepDialog::initializeFields(const DataFrameSpec& input, const DataFrameSpec& output) const {
    _ui->inputFields->setIconSize(fieldIconSize);
    _ui->outputFields->setIconSize(fieldIconSize);
    for (size32 i = 0; i < input.size(); i++) {
        QListWidgetItem* item = new QListWidgetItem();
        const FieldSpecPtr field = input.getField(i);
        // store field Id from dataframe in data
        item->setText(QString::fromStdString(field->name()));
        item->setData(Qt::UserRole, QString::fromStdString(field->id()));
        item->setIcon(fieldIcon(field->type()));
        // links start at the end of an input field name (textEnd), which expects left aligned text
        item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        _ui->inputFields->addItem(item);
    }

    for (size32 i = 0; i < output.size(); i++) {
        QListWidgetItem* item = new QListWidgetItem();
        const FieldSpecPtr field = output.getField(i);
        // store field Id from dataframe in data
        item->setText(QString::fromStdString(field->name()));
        item->setData(Qt::UserRole, QString::fromStdString(field->id()));
        item->setIcon(fieldIcon(field->type()));
        item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        _ui->outputFields->addItem(item);
    }
    fitListWidths();
}

/**
 * Make each field list only as wide as its longest field, plus 30 pixels (room for a port and the scroll bar),
 * kept between 150 and 400 pixels. Call this after the fields are added.
 */
void MapStepDialog::fitListWidths() const {
    constexpr int extraWidth = 30;
    constexpr int minListWidth = 150;
    constexpr int maxListWidth = 400;
    for (QListWidget* list : {_ui->inputFields, _ui->outputFields}) {
        const int width = list->sizeHintForColumn(0) + 2 * list->frameWidth() + extraWidth;
        list->setFixedWidth(std::clamp(width, minListWidth, maxListWidth));
    }
    _overlay->update();
}

MapStepDialog::~MapStepDialog() {
    // overlay paints from _ui, so remove it first
    _overlay.reset();
    _functionBoxes.clear();
    delete _ui;
}

void MapStepDialog::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);
    if (!_overlay) {
        return;
    }
    _overlay->setGeometry(rect());
    _overlay->raise();
    updateLinks();
}

/**
 * Mappings given to the constructor are drawn here: before the dialog is shown, the fields have no position,
 * so updateLinks() hides every function box.
 */
void MapStepDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    // the lists place their items later (delayed layout). place them now, so the boxes can line up with them
    _ui->inputFields->doItemsLayout();
    _ui->outputFields->doItemsLayout();
    updateLinks();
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
 * Point (in dialog coordinates) where a line attaches to an item. A port (small circle) is drawn on it.
 * Input fields: just right of the end of the field name. Output fields: in the left padding, before the icon.
 */
QPoint MapStepDialog::anchorPoint(const QListWidget* list, const QListWidgetItem* item) const {
    const QRect itemRect = list->visualItemRect(item);
    const int x = (list == _ui->inputFields) ? textEnd(list, item) + portGap + portRadius : itemRect.left() + portRadius;
    const QPoint viewportPoint(x, visibleCentreY(itemRect));
    return list->viewport()->mapTo(this, viewportPoint);
}

bool MapStepDialog::eventFilter(QObject* watched, QEvent* event) {
    if (watched == _ui->functionFrame) {
        if (event->type() == QEvent::Resize) {
            updateLinks();
        }
        return QDialog::eventFilter(watched, event);
    }
    if (event->type() == QEvent::MouseButtonPress) {
        const auto it = std::ranges::find_if(_functionBoxes, [watched](const FunctionBox& box) { return box.label.get() == watched; });
        if (it != _functionBoxes.end()) {
            // selecting the output field selects the box (updateBoxSelection)
            _ui->outputFields->setCurrentItem(it->output);
            return QDialog::eventFilter(watched, event);
        }
    }
    if (event->type() == QEvent::MouseButtonDblClick) {
        const auto it = std::ranges::find_if(_functionBoxes, [watched](const FunctionBox& box) { return box.label.get() == watched; });
        if (it != _functionBoxes.end()) {
            const QListWidgetItem* input = it->inputs.empty() ? nullptr : it->inputs.front();
            const QListWidgetItem* output = it->output;
            // rebuildLinks() deletes the labels, so open the dialog after the label has handled this event
            QTimer::singleShot(0, this, [this, input, output] { openFunctionDialog(input, output); });
            return true;
        }
    }
    QListWidget* list = listForViewport(watched);
    if (list == nullptr) {
        return QDialog::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::Resize:
            // field positions change with the list size, so the function boxes move too
            updateLinks();
            break;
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
 * Lines (in dialog coordinates) drawn for a link. A link with a function goes through its function box.
 *
 * @return empty if one of the link's fields is scrolled out of view
 */
std::vector<QLine> MapStepDialog::linkLines(const FieldLink& link) const {
    if (const FunctionBox* box = boxFor(link.second)) {
        return boxLines(*box);
    }
    // 1 pixel wider: an input anchor is the first pixel right of its field, which can be just outside the viewport
    const QRect inputArea(_ui->inputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->inputFields->viewport()->size() + QSize(1, 0));
    const QRect outputArea(_ui->outputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->outputFields->viewport()->size());

    const QPoint from = anchorPoint(_ui->inputFields, link.first);
    const QPoint to = anchorPoint(_ui->outputFields, link.second);
    if (!inputArea.contains(from) || !outputArea.contains(to)) {
        return {};
    }
    return {QLine(from, to)};
}

/**
 * Lines (in dialog coordinates) for a function box: one from each visible input field to the box's left side,
 * and one from the box's right side to the output field.
 *
 * @return empty if the box is hidden (its output field is scrolled out of view)
 */
std::vector<QLine> MapStepDialog::boxLines(const FunctionBox& box) const {
    if (box.label->isHidden()) {
        return {};
    }
    const QRect boxRect(box.label->mapTo(this, QPoint(0, 0)), box.label->size());
    // the box has the same rect as its output row, so this is level with the output anchor
    const int centreY = visibleCentreY(boxRect);
    // the box ports touch the box sides
    const QPoint boxLeft(boxRect.left() - portRadius, centreY);
    const QPoint boxRight(boxRect.right() + 1 + portRadius, centreY);
    // 1 pixel wider: an input anchor is the first pixel right of its field, which can be just outside the viewport
    const QRect inputArea(_ui->inputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->inputFields->viewport()->size() + QSize(1, 0));

    std::vector<QLine> lines;
    for (const QListWidgetItem* input : box.inputs) {
        const QPoint from = anchorPoint(_ui->inputFields, input);
        if (inputArea.contains(from)) {
            lines.emplace_back(from, boxLeft);
        }
    }
    lines.emplace_back(boxRight, anchorPoint(_ui->outputFields, box.output));
    return lines;
}

/**
 * @return null if no function writes to output
 */
const FunctionBox* MapStepDialog::boxFor(const QListWidgetItem* output) const {
    const auto it = std::ranges::find(_functionBoxes, output, &FunctionBox::output);
    return it == _functionBoxes.end() ? nullptr : &*it;
}

/**
 * @return null if no input field has fieldId
 */
QListWidgetItem* MapStepDialog::inputItem(const Id& fieldId) const {
    // field Ids are stored in Qt::UserRole by initializeFields()
    const QString id = QString::fromStdString(fieldId);
    for (int row = 0; row < _ui->inputFields->count(); row++) {
        QListWidgetItem* item = _ui->inputFields->item(row);
        if (item->data(Qt::UserRole).toString() == id) {
            return item;
        }
    }
    return nullptr;
}

void MapStepDialog::addFunctionBox(std::vector<QListWidgetItem*> inputs, QListWidgetItem* output, const QString& name) {
    auto label = std::make_unique<QLabel>(name, _ui->functionFrame);
    // the function icon is at the left of the box (style sheet background-image), so the name follows it
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    label->setObjectName("functionBox");
    // the selector stops the box from taking the background of functionFrame's style sheet
    label->setToolTip(name + tr(" (double click to change)"));
    label->installEventFilter(this);  // double click opens FunctionDialog
    label->setMaximumWidth(200);
    label->setMinimumWidth(80);
    label->hide();  // updateLinks() shows it when its output field is in view
    _functionBoxes.push_back({.inputs = std::move(inputs), .output = output, .label = std::move(label)});
}

/**
 * Each function box has the same top and height as its output row, so (with the same bottom margin in the
 * style sheet) its visible box is level with the visible output field.
 * It is as wide as its function name (never wider than functionFrame), and centred in functionFrame.
 * A box whose output field is scrolled out of view is hidden.
 */
void MapStepDialog::updateLinks() const {
    if (!_overlay) {
        return;
    }
    const QRect outputArea(_ui->outputFields->viewport()->mapTo(this, QPoint(0, 0)), _ui->outputFields->viewport()->size());
    const int frameWidth = _ui->functionFrame->width();
    const int maxWidth = frameWidth - 2 * boxMargin;
    for (const FunctionBox& box : _functionBoxes) {
        const QPoint to = anchorPoint(_ui->outputFields, box.output);
        if (maxWidth <= 0 || !outputArea.contains(to)) {
            box.label->hide();
            continue;
        }
        // as wide as the function name, centred in functionFrame
        const int width = std::min(box.label->sizeHint().width() + 2 * boxPadding, maxWidth);
        const QRect rowRect = _ui->outputFields->visualItemRect(box.output);
        const QPoint rowTop = _ui->functionFrame->mapFrom(this, _ui->outputFields->viewport()->mapTo(this, rowRect.topLeft()));
        box.label->setGeometry((frameWidth - width) / 2, rowTop.y(), width, rowRect.height());
        box.label->show();
    }
    _overlay->update();
}

/**
 * QLabel has no :selected state, so a box carries a "selected" property for the
 * QLabel#functionBox[selected="true"] style sheet rule. The style is re-polished when the property changes.
 */
void MapStepDialog::updateBoxSelection() {
    for (const FunctionBox& box : _functionBoxes) {
        const bool selected = box.output->isSelected();
        if (box.label->property("selected").toBool() == selected) {
            continue;
        }
        box.label->setProperty("selected", selected);
        box.label->style()->unpolish(box.label.get());
        box.label->style()->polish(box.label.get());
    }
    // the links of a selected box are drawn darker
    if (_overlay) {
        _overlay->update();
    }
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
        for (const QLine& line : linkLines(link)) {
            const double distance = distanceToSegment(QPointF(pos), QLineF(line));
            if (distance <= nearestDistance) {
                nearest = link;
                nearestDistance = distance;
            }
        }
    }
    return nearest;
}

void MapStepDialog::deleteLink(const FieldLink& link) {
    removeMapping(link.first, link.second);
    // the link's function box (if any) goes too
    rebuildLinks();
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
        openFunctionDialog(link->first, link->second);
    }
}

/**
 * Opened from the "Add transform" menu of a link, or by a double click on a function box.
 * The transform widgets replace the mappings to the output field, so the links are rebuilt after a save.
 */
void MapStepDialog::openFunctionDialog(const QListWidgetItem* input, const QListWidgetItem* output) {
    // field Ids are stored in Qt::UserRole by initializeFields()
    FieldSpecPtr inField;
    if (input != nullptr) {
        inField = _input.getField(input->data(Qt::UserRole).toString().toStdString());
    }
    const FieldSpecPtr outField = _output.getField(output->data(Qt::UserRole).toString().toStdString());
    // a function box shows the output's current function, so FunctionDialog starts with it selected
    const FunctionBox* box = boxFor(output);
    const QString function = (box != nullptr) ? box->label->text() : QString();
    FunctionDialog fg(_input, _output, inField, outField, _mapStep, function, this);

    if (fg.exec()) {
        // a transform can replace links (e.g. a concat replaces the links to its output field)
        rebuildLinks();
    }
}

/**
 * One link per single mapping of the map step. A single mapping with a function, a concat and a formula
 * each get a function box. Concats and formulas have no link, so a right click does not select them.
 * list rows are in field order (initializeFields), the same as map step positions
 */
void MapStepDialog::rebuildLinks() {
    _links.clear();
    _functionBoxes.clear();
    for (const SingleTransform& tf : _mapStep->mapping()) {
        QListWidgetItem* inputItem = _ui->inputFields->item(static_cast<int>(tf.inputPos));
        QListWidgetItem* outputItem = _ui->outputFields->item(static_cast<int>(tf.outputPos));
        if (inputItem == nullptr || outputItem == nullptr) {
            continue;
        }
        _links.emplace_back(inputItem, outputItem);
        if (tf.function) {
            const std::string& name = tf.functionName.empty() ? defaultFunctionName : tf.functionName;
            addFunctionBox({inputItem}, outputItem, QString::fromStdString(name));
        }
    }

    for (const ConcatTransform& concat : _mapStep->concatMapping()) {
        QListWidgetItem* outputItem = _ui->outputFields->item(static_cast<int>(concat.outputPos));
        if (outputItem == nullptr) {
            continue;
        }
        std::vector<QListWidgetItem*> inputs;
        for (const size32 pos : concat.inputPos) {
            if (QListWidgetItem* item = _ui->inputFields->item(static_cast<int>(pos))) {
                inputs.push_back(item);
            }
        }
        addFunctionBox(std::move(inputs), outputItem, FUNC_CONCATENATE);
    }

    for (const FormulaTransform& formula : _mapStep->formulaMapping()) {
        QListWidgetItem* outputItem = _ui->outputFields->item(static_cast<int>(formula.outputPos));
        if (outputItem == nullptr) {
            continue;
        }
        std::vector<Id> fieldIds;
        collectFieldIds(formula.expression, fieldIds);
        std::vector<QListWidgetItem*> inputs;
        for (const Id& fieldId : fieldIds) {
            if (QListWidgetItem* item = inputItem(fieldId)) {
                inputs.push_back(item);
            }
        }
        addFunctionBox(std::move(inputs), outputItem, formulaName);
    }
    updateBoxSelection();
    updateLinks();
}

void MapStepDialog::paintLinks(QPainter& painter) const {
    QColor linkColor = _ui->mappingCanvas->palette().color(QPalette::WindowText);
    linkColor.setAlpha(linkAlpha);
    const QPen linkPen(linkColor, linkWidth, Qt::SolidLine, Qt::FlatCap);
    // the lines of a selected function box use the highlight colour
    const QPen selectedPen(_ui->mappingCanvas->palette().color(QPalette::Highlight), linkWidth, Qt::SolidLine, Qt::FlatCap);
    // a port is drawn on each end of each visible line, after the lines, so it covers their ends
    std::vector<std::pair<QPoint, const QPen*>> ports;
    const auto drawLines = [&painter, &ports](const std::vector<QLine>& lines, const QPen& pen) {
        painter.setPen(pen);
        for (const QLine& line : lines) {
            painter.drawLine(line);
            ports.emplace_back(line.p1(), &pen);
            ports.emplace_back(line.p2(), &pen);
        }
    };

    painter.setClipRegion(linkClipRegion());
    for (const FieldLink& link : _links) {
        // links with a function are drawn with their box below. lines of fields scrolled out of view are skipped
        if (boxFor(link.second) == nullptr) {
            drawLines(linkLines(link), linkPen);
        }
    }
    for (const FunctionBox& box : _functionBoxes) {
        drawLines(boxLines(box), box.output->isSelected() ? selectedPen : linkPen);
    }

    painter.setClipping(false);
    painter.setBrush(_ui->mappingCanvas->palette().color(QPalette::Window));
    for (const auto& [centre, pen] : ports) {
        painter.setPen(QPen(pen->color(), 1.0));
        painter.drawEllipse(centre, portRadius, portRadius);
    }
    painter.setBrush(Qt::NoBrush);

    // the drag line may cross the field under the cursor
    if (_dragging && _dragItem != nullptr) {
        painter.setPen(QPen(_ui->mappingCanvas->palette().color(QPalette::Highlight), 2, Qt::DashLine, Qt::FlatCap));
        painter.drawLine(anchorPoint(_dragList, _dragItem), _dragCurrent);
    }
}

/**
 * Region links are drawn in (dialog coordinates): the dialog without the visible function boxes,
 * so no link end is drawn on a box border. Fields have no border, so links may start and end inside their rows.
 */
QRegion MapStepDialog::linkClipRegion() const {
    QRegion region(rect());
    for (const FunctionBox& box : _functionBoxes) {
        if (!box.label->isHidden()) {
            region -= visibleRect(QRect(box.label->mapTo(this, QPoint(0, 0)), box.label->size()));
        }
    }
    return region;
}

/**
 * Create a mapping between an input field and an output field.
 *
 * @return false if the output field is already mapped (from this or another input field)
 */
bool MapStepDialog::createMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) const {
    QString sourceField = inputField->text();
    QString destField = outputField->text();
    Id sourceId = inputField->data(Qt::UserRole).toString().toStdString();
    Id destId = outputField->data(Qt::UserRole).toString().toStdString();
    const bool created = _mapStep->map(sourceId, destId);
    return created;
}

void MapStepDialog::removeMapping(const QListWidgetItem* inputField, const QListWidgetItem* outputField) const {
    const Id sourceId = inputField->data(Qt::UserRole).toString().toStdString();
    const Id destId = outputField->data(Qt::UserRole).toString().toStdString();
    _mapStep->removeMapping(_mapStep->inputFields().getPosition(sourceId), _mapStep->outputFields().getPosition(destId));
}
}  // namespace dtp
