// build the project (run Qt uic code generator) to get "ui_DataFrameTab.h" resolved
#include "DataFrameTab.h"

#include <ui_DataFrameTab.h>

#include <random>
#include <qscrollbar.h>
#include <qsettings.h>
#include <QStandardItemModel>
#include <QClipboard>
#include <QToolTip>
#include <QProxyStyle>
#include <spdlog/sinks/basic_file_sink.h>

#include "FilterTableDelegate.h"
#include "QtUtil.h"
#include "model/dataframe/ColumnStatistics.h"
#include "core/PubSub.h"
#include "core/StrUtil.h"
#include "io/Directory.h"
#include "math/Rand.h"
#include "model/DataFrameQtModel.h"
#include "model/DataFrameQtSortModel.h"
#include "model/FilterQtModel.h"
#include "model/TableUI.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrameMessage.h"
#include "stats/Summary.h"

#include <qevent.h>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrameTab", LOG_FILE());

static constexpr size32 MIN_ROWS_IN_DATA = 40;

namespace {
// shortens the hover delay before QEvent::ToolTip fires, so the column-type tooltip on
// dataFrameTable's header appears almost immediately instead of after Qt's default ~700ms
class HeaderToolTipStyle : public QProxyStyle {
   public:
    using QProxyStyle::QProxyStyle;

    static constexpr int DELAY_TOOLTIP_MS = 100;

    int styleHint(StyleHint hint, const QStyleOption* option = nullptr, const QWidget* widget = nullptr,
                  QStyleHintReturn* returnData = nullptr) const override {
        if (hint == SH_ToolTip_WakeUpDelay) return DELAY_TOOLTIP_MS;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }
};

// Compiles user-typed filter text case-insensitively. An invalid pattern (e.g. a lone '(' or '[')
// never matches anything in QString::contains(), which would silently hide every row - so report
// the error in a tooltip under `anchor` and fall back to matching the text literally.
QRegularExpression filterRegex(const QString& text, const QWidget* anchor) {
    QRegularExpression regex(text, QRegularExpression::CaseInsensitiveOption);
    if (regex.isValid()) return regex;

    const QString error = QString("Invalid filter pattern (%1) - matching as plain text").arg(regex.errorString());
    logger->warn("Filter '{}': {}", text.toStdString(), error.toStdString());
    if (anchor != nullptr) QToolTip::showText(anchor->mapToGlobal(QPoint(0, anchor->height())), error, nullptr);
    return QRegularExpression(QRegularExpression::escape(text), QRegularExpression::CaseInsensitiveOption);
}
}  // namespace

DataFrameTab::DataFrameTab(const std::string& name, QWidget* parent) : QFrame(parent), _id(name), _tabName(name), _ui(new Ui::DataFrameTab) {
    _ui->setupUi(this);
    _ui->dataFrameTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    _ui->dataFrameTable->horizontalHeader()->setStretchLastSection(true);
    _ui->dataFrameTable->horizontalHeader()->installEventFilter(this);
    QHeaderView* dataHeader = _ui->dataFrameTable->horizontalHeader();
    // The default constructor delegates to qApp->style() dynamically without taking ownership of it.
    auto* headerStyle = new HeaderToolTipStyle();
    headerStyle->setParent(dataHeader);  // tie lifetime to the header
    dataHeader->setStyle(headerStyle);

    _ui->filterTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    _ui->filterTable->horizontalHeader()->setStretchLastSection(true);

    _ui->filterTable->setModel(new QStandardItemModel(this));
    _ui->filterTable->setItemDelegate(new FilterTableDelegate(this));
    // Install event filter for filterTable to handle key press events
    _ui->filterTable->installEventFilter(this);
    // Allow entering edit mode as soon as the current item changes (single click)
    _ui->filterTable->setEditTriggers(QAbstractItemView::CurrentChanged | QAbstractItemView::EditKeyPressed);

    // Listen to column resize events
    connect(_ui->dataFrameTable->horizontalHeader(), &QHeaderView::sectionResized, this,
            [this](int col, int oldSize, int newSize) { resizeSingleFilterColumn(col, oldSize, newSize); });

    connect(_ui->dataFrameTable->horizontalScrollBar(), &QScrollBar::sliderMoved, this, [this](int value) { handleDataHorizontalScroll(value); });

    connect(_ui->filterTable, &QTableView::entered, this, [this](const QModelIndex& index) {
        // When cell is entered via tab/click, don't select all text
        if (auto* editor = _ui->filterTable->indexWidget(index)) {
            if (auto* lineEdit = qobject_cast<QLineEdit*>(editor)) {
                lineEdit->deselect();
                lineEdit->setCursorPosition(lineEdit->text().size());
            }
        }
    });

    connect(_ui->filterText, &QLineEdit::editingFinished, this, [this]() { applyQuickFilter(); });
}

DataFrameTab::~DataFrameTab() {
    delete _ui;
}

bool DataFrameTab::eventFilter(QObject* obj, QEvent* event) {
    if (event == nullptr) return false;

    if (obj == _ui->filterTable && event->type() == QEvent::KeyPress) {
        const QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent != nullptr && keyEvent->key() == Qt::Key_Tab) {
            resizeAllFilterColumns();
            return false;
        }
    }

    // tooltip on column title  shows it's data type
    if (obj == _ui->dataFrameTable->horizontalHeader() && event->type() == QEvent::ToolTip) {
        const QHelpEvent* helpEvent = dynamic_cast<QHelpEvent*>(event);
        if (helpEvent) {
            QHeaderView* header = _ui->dataFrameTable->horizontalHeader();
            const int col = header->logicalIndexAt(helpEvent->pos());

            // column 0 is the UI-only row-number column, not part of the dataframe - real dataframe
            // column i sits at view index i+1, so it has no column type of its own to show here.
            const DataFrameQtModel* model = dataframeModel();
            const DataFramePtr df = (model != nullptr && col > 0) ? model->dataFrame() : nullptr;
            const DataFrameMetadataPtr metadata = df ? df->metadata() : nullptr;

            if (metadata && metadata->columnTypesKnown()) {
                QToolTip::showText(helpEvent->globalPos(), columnTypeToQString(metadata->columnType(col - 1)), header);
            } else {
                QToolTip::hideText();
            }
        }
        return true;
    }
    return QFrame::eventFilter(obj, event);
}

/**
 * Hookup model events and other things
 * Should be called after model added in file controller
 */
void DataFrameTab::processModelAdded() {
    const QItemSelectionModel* model = _ui->dataFrameTable->selectionModel();
    if (model != nullptr) connect(model, &QItemSelectionModel::selectionChanged, this, &DataFrameTab::tableSelectionChanged);

    const QAbstractItemModel* filterModel = _ui->filterTable->model();
    if (filterModel != nullptr) connect(filterModel, &QAbstractItemModel::dataChanged, this, &DataFrameTab::applyRowFilter);
}

// resize filter
void DataFrameTab::resizeAllFilterColumns() const {
    QTableView* filter = _ui->filterTable;
    // filterTable mirrors dataFrameTable's columns 1:1, including the row-number column at 0
    for (int i = 0; i <= _columns; i++) {
        int frameColWidth = _ui->dataFrameTable->columnWidth(i);
        filter->setColumnWidth(i, frameColWidth);
    }
}

void DataFrameTab::resizeSingleFilterColumn(int column, int oldSize, int newSize) const {
    if (oldSize == newSize) return;

    QTableView* filter = _ui->filterTable;
    // filterTable mirrors dataFrameTable's columns 1:1, including the row-number column at 0
    int frameColWidth = _ui->dataFrameTable->columnWidth(column);
    filter->setColumnWidth(column, frameColWidth);
}

void DataFrameTab::setId(const Id& newId) {
    _id = newId;
}

void DataFrameTab::setRows(size32 rows) const {
    _ui->rowText->setText(thousandsSeparatorInt(rows));
}

static QString columnWidthKey(const std::string& tabName, int col) {
    return QString("%1_%2").arg(QString::fromStdString(tabName)).arg(col);
}

void DataFrameTab::saveColumnWidths() const {
    QSettings settings;
    // the row-number column (view index 0) is not part of the dataframe, so it isn't persisted -
    // real dataframe column i lives at view index i+1
    for (int i = 0; i < _columns; ++i) {
        int width = _ui->dataFrameTable->columnWidth(i + 1);
        QString f = columnWidthKey(_tabName, i);
        settings.setValue(f, width);
    }
    settings.sync();  // save to disk
    logger->debug("Saved user specified column widths to settings");
}

// restore column widths from settings. User resized columns - we honor their choice
void DataFrameTab::restoreUserModifiedColumnWidths() const {
    QSettings settings;
    for (int i = 0; i < _columns; ++i) {
        QString f = columnWidthKey(_tabName, i);
        QVariant value = settings.value(f);
        if (value.isValid()) {
            _ui->dataFrameTable->setColumnWidth(i + 1, value.toInt());
        }
    }
    logger->debug("Restored user specified column widths from settings");
}

void DataFrameTab::setColumns(size32 cols) {
    _columns = cols;
    _ui->columnText->setText(thousandsSeparatorInt(cols));
}

void DataFrameTab::applyFonts(const QFont& cellFont, const QFont& headerFont) const {
    constexpr int rowPadding = 6;

    QTableView* table = _ui->dataFrameTable;
    table->setFont(cellFont);
    table->horizontalHeader()->setFont(headerFont);
    // a QHeaderView::section stylesheet rule pins the header viewport's font at polish time, so the
    // header font no longer propagates to it - and the viewport's font is the one the labels are drawn with
    table->horizontalHeader()->viewport()->setFont(headerFont);
    table->verticalHeader()->setDefaultSectionSize(QFontMetrics(cellFont).height() + rowPadding);

    if (table->model() == nullptr) return;
    determineColumnWidths();
    restoreUserModifiedColumnWidths();
}

void DataFrameTab::determineColumnWidths() const {
    constexpr int padding = 26;
    constexpr int rowNumberPadding = 26;

    // adjust column size columns by width of column header and column data - whichever is wider
    if (_ui->dataFrameTable->model()) {
        const DataFrameQtModel* model = dataframeModel();
        if (model != nullptr) {
            const DataFramePtr df = model->dataFrame();
            const QFontMetrics fm = _ui->dataFrameTable->fontMetrics();
            const QFontMetrics headerFm = _ui->dataFrameTable->horizontalHeader()->fontMetrics();

            // row-number column: wide enough for the largest row number that will be shown
            const QString maxRowNumber = QString::number(df->rowCount());
            _ui->dataFrameTable->setColumnWidth(dtp::ROWNUMBER_COLUMN, fm.horizontalAdvance(maxRowNumber) + rowNumberPadding);

            for (size32 col = 0; col < df->columnCount(); ++col) {
                const int viewCol = col + 1;  // real dataframe column col sits at view index col+1
                QVariant headerValue = model->headerData(viewCol, Qt::Horizontal, Qt::DisplayRole);
                int headerWidth = headerFm.averageCharWidth() * headerValue.toString().size() + padding;
                int dataWidth = fm.averageCharWidth() * df->estimateColumnWidth(col) + padding;
                _ui->dataFrameTable->setColumnWidth(viewCol, (std::max)(headerWidth, dataWidth));
            }
            resizeAllFilterColumns();  // this is needed
        } else {
            logger->error("No dataframe model so can't determine column widths");
        }
    }
}

const Id& DataFrameTab::id() const {
    return _id;
}

// data frame shown in this Tab
/**
 *
 * @return NO_ID id dataframe model not found
 */
Id DataFrameTab::dataframeId() const {
    const DataFrameQtModel* model = dataframeModel();
    if (model == nullptr) {
        logger->error("Dataframe has no model so no dataframe id found. Major bug.");
        return NO_ID;
    }
    return model->dataFrame()->id();
}

// convenience method
DataFrameQtModel* DataFrameTab::dataframeModel() const {
    const DataFrameQtSortModel* model = sortModel();
    if (model == nullptr) return nullptr;
    return qobject_cast<DataFrameQtModel*>(model->sourceModel());
}

// convenience method - the data table's model is always a DataFrameQtSortModel proxying a
// DataFrameQtModel, so this qobject_cast is repeated in every method that needs the proxy.
DataFrameQtSortModel* DataFrameTab::sortModel() const {
    return qobject_cast<DataFrameQtSortModel*>(_ui->dataFrameTable->model());
}

// DataFrameQtModel loads rows lazily in batches (see canFetchMore/fetchMore), so
// model->index(row, ...) is invalid - and scrollTo() on it a silent no-op - for a row beyond
// what has been fetched so far. Force-fetch up to the target row before jumping straight to it
// (as opposed to scrolling incrementally, which triggers Qt's normal lazy-fetch-on-scroll).
void DataFrameTab::ensureRowLoaded(QAbstractItemModel* model, size32 row) {
    while (static_cast<size32>(model->rowCount()) <= row && model->canFetchMore(QModelIndex())) {
        model->fetchMore(QModelIndex());
    }
}

// Proxy index of the first row at or after sourceRow that passes the proxy's filter, falling
// back to the last passing row before it. Fetches source rows only as far as needed to find
// one, so a match near sourceRow avoids loading (and filtering) the rest of the file.
// Returns an invalid index if no row passes.
QModelIndex DataFrameTab::nearestFilteredRow(QAbstractItemModel* source, const QAbstractProxyModel* proxy, size32 sourceRow) {
    for (size32 row = sourceRow;; ++row) {
        ensureRowLoaded(source, row);
        if (row >= static_cast<size32>(source->rowCount())) break;  // end of file
        const QModelIndex index = proxy->mapFromSource(source->index(static_cast<int>(row), 0));
        if (index.isValid()) return index;
    }
    // reaching the end of the file loaded everything, so rows before sourceRow are present
    const size32 loaded = static_cast<size32>(source->rowCount());
    for (size32 row = (std::min)(sourceRow, loaded); row-- > 0;) {
        const QModelIndex index = proxy->mapFromSource(source->index(static_cast<int>(row), 0));
        if (index.isValid()) return index;
    }
    return {};
}

//----------------------------------------------------------
// SLOTS
//----------------------------------------------------------

void DataFrameTab::tableSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected) {
    // add selected to our own list of selected, and remove deselected

    if (selected.indexes().size() == 1) {
        // copy selection to clipboard
        QClipboard* clipboard = QApplication::clipboard();
        QString data = selected.indexes().first().data().toString();
        clipboard->setText(data);
    }
    // selection indexes are in the sorted/filtered proxy's coordinate space - map back to the
    // source DataFrame's row/column, otherwise a sorted table reads the wrong cells below.
    const DataFrameQtSortModel* proxyModel = sortModel();
    const DataFrameQtModel* dfModel = dataframeModel();

    if (proxyModel != nullptr && dfModel != nullptr) {
        const DataFramePtr df = dfModel->dataFrame();
        // remove deselected
        for (const QModelIndex& index : deselected.indexes()) {
            const QModelIndex sourceIndex = proxyModel->mapToSource(index);
            if (sourceIndex.column() == dtp::ROWNUMBER_COLUMN) continue;
            _selectedCells.erase({static_cast<size32>(sourceIndex.column() - 1), static_cast<size32>(sourceIndex.row())});
        }
        for (const QModelIndex& index : selected.indexes()) {
            const QModelIndex sourceIndex = proxyModel->mapToSource(index);
            // row number column excluded - it's UI-only, not a dataframe column, so the key stores
            // the real dataframe column index (source column shifted back by the row-number column)
            if (sourceIndex.column() == dtp::ROWNUMBER_COLUMN) continue;
            const size32 col = sourceIndex.column() - 1;
            const size32 row = sourceIndex.row();
            // only read/parse cells not already held - the rest of the selection keeps its cached value
            auto [it, inserted] = _selectedCells.try_emplace({col, row});
            if (inserted) it->second = strutil::parseNumber<double>(df->at(col, row));
        }

        // mean, min, max, and so on
        calculateSummaryFields();
    }

    if (_selectedCells.size() == 1) {
        if (dfModel == nullptr) return;
        ColumnSelectedMessage msg(dfModel->dataFrame(), _selectedCells.begin()->first.first);
        PubSub::instance()->publish(msg);
    }
}

// mean, min, max etc
void DataFrameTab::calculateSummaryFields() {
    // values were parsed when each cell was selected (tableSelectionChanged), so this touches
    // no cell data - just the cached numbers
    std::vector<double> valueList;
    valueList.reserve(_selectedCells.size());
    for (const auto& value : _selectedCells | std::views::values) {
        if (value.has_value()) valueList.push_back(value.value());
    }
    // now calculate summary details from list of numeric atoms
    NumericStatistics stats;
    selectedCellSummary(stats, valueList);

    // update UI
    updateSummaryFields(stats);
}

void DataFrameTab::updateSummaryFields(const NumericStatistics& stats) const {
    if (!isUndefined(stats.sum))
        _ui->sumText->setText(thousandsSeparator(stats.sum));
    else
        _ui->sumText->setText("-");

    if (!isUndefined(stats.min))
        _ui->minText->setText(thousandsSeparator(stats.min));
    else
        _ui->minText->setText("-");

    if (!isUndefined(stats.max))
        _ui->maxText->setText(thousandsSeparator(stats.max));
    else
        _ui->maxText->setText("-");

    if (!isUndefined(stats.mean))
        _ui->meanText->setText(thousandsSeparator(stats.mean));
    else
        _ui->meanText->setText("-");

    if (!isUndefined(stats.median))
        _ui->medianText->setText(thousandsSeparator(stats.median));
    else
        _ui->medianText->setText("-");
}

void DataFrameTab::navigateToStart() const {
    QTableView* view = _ui->dataFrameTable;
    view->scrollToTop();
}

void DataFrameTab::navigateToMiddle() {
    QTableView* view = _ui->dataFrameTable;
    DataFrameQtModel* dfModel = dataframeModel();
    const DataFrameQtSortModel* proxy = sortModel();
    if (dfModel == nullptr || proxy == nullptr) return;

    const size32 rows = dfModel->dataFrame()->rowCount();
    QAbstractItemModel* model = _ui->dataFrameTable->model();

    size32 middle = 0;
    if (rows > MIN_ROWS_IN_DATA) middle = rows / 2;

    // "middle" is always the middle of the file. With a filter active, the proxy's row count
    // is the number of matches so far, so fetching until it passes `middle` would scan the
    // whole file (and model->index(middle) is invalid if there are fewer matches). Instead
    // fetch source rows only up to the middle and jump to the matching row nearest it.
    QPersistentModelIndex target;
    if (proxy->hasFilter()) {
        target = nearestFilteredRow(dfModel, proxy, middle);
    } else {
        ensureRowLoaded(model, middle);
        target = model->index(static_cast<int>(middle), 0);
    }
    if (!target.isValid()) return;  // no rows pass the filter

    // ensureRowLoaded() just drove a burst of beginInsertRows/endInsertRows batches - the view's
    // row geometry/scrollbar range only catches up once it processes those queued layout events.
    // Without pumping the event loop here, scrollTo() below computes its target position against
    // the view's still-stale geometry (as of before this fetch) and lands near whatever was
    // already laid out, not the true middle - a known "scrollTo() needs the view to handle an
    // event first" issue: https://stackoverflow.com/questions/50989433
    QApplication::processEvents();
    view->scrollTo(target, QAbstractItemView::PositionAtCenter);
}

void DataFrameTab::navigateToEnd() const {
    QTableView* view = _ui->dataFrameTable;
    QAbstractItemModel* model = _ui->dataFrameTable->model();
    auto dfModel = dataframeModel();
    if (dfModel == nullptr) return;
    const size32 rows = dfModel->dataFrame()->rowCount();

    // scrollToBottom() only scrolls to the bottom of what's already fetched (see
    // ensureRowLoaded), so force-fetch every row first or it stops at the first batch (~20000
    // rows) for large dataframes.
    if (rows > 0) ensureRowLoaded(model, rows - 1);
    view->scrollToBottom();
}

void DataFrameTab::navigateToRandom() {
    QTableView* view = _ui->dataFrameTable;
    DataFrameQtModel* dfModel = dataframeModel();
    const DataFrameQtSortModel* proxy = sortModel();
    if (dfModel == nullptr || proxy == nullptr) return;
    const size32 rows = dfModel->dataFrame()->rowCount();
    QAbstractItemModel* model = _ui->dataFrameTable->model();

    size32 randomRow = 0;
    if (rows > MIN_ROWS_IN_DATA) randomRow = randomSize32(rows);

    // randomRow is a source (file) row - with a filter active the proxy can't be indexed by it
    // (see navigateToMiddle), so jump to the matching row nearest it instead.
    QModelIndex target;
    if (proxy->hasFilter()) {
        target = nearestFilteredRow(dfModel, proxy, randomRow);
    } else if (rows - randomRow > MIN_ROWS_IN_DATA) {
        ensureRowLoaded(model, randomRow);
        target = model->index(static_cast<int>(randomRow), 0);
    } else {
        navigateToEnd();  // force-fetches all rows; a bare scrollToBottom() stops at the first batch
        return;
    }
    if (!target.isValid()) return;  // no rows pass the filter
    view->scrollTo(target);
}

void DataFrameTab::navigateUp() const {
    QTableView* view = _ui->dataFrameTable;
    QAbstractItemModel* model = _ui->dataFrameTable->model();
    if (model == nullptr) return;

    int firstVisible = view->rowAt(0);
    int scrollStep = 3;
    int scrollTo = firstVisible - scrollStep;

    if (scrollTo <= 0)
        view->scrollToTop();
    else
        view->scrollTo(model->index(scrollTo, 0), QAbstractItemView::PositionAtTop);
}

void DataFrameTab::navigateDown() const {
    QTableView* view = _ui->dataFrameTable;
    QAbstractItemModel* model = _ui->dataFrameTable->model();
    if (model == nullptr) return;

    const int rows = model->rowCount();
    if (rows == 0) return;

    const int firstVisible = view->rowAt(0);
    constexpr int scrollStep = 3;
    const int scrollTo = firstVisible + scrollStep;

    // past the last row there is no valid index to scroll to
    if (scrollTo >= rows)
        view->scrollToBottom();
    else
        view->scrollTo(model->index(scrollTo, 0), QAbstractItemView::PositionAtTop);
}

/**
 * call this when editing is complete (lost focus or hit return), not on every key press.
 * For very large files, this causes UI to hang.
 */
void DataFrameTab::applyQuickFilter() const {
    applyQuickFilter(_ui->filterText->text().trimmed());
}

/**
 * call this when editing is complete (lost focus or hit return), not on every key press.
 * For very large files, this causes UI to hang.
 */
void DataFrameTab::applyQuickFilter(const QString& filter) const {
    DataFrameQtSortModel* model = sortModel();
    if (model == nullptr) return;

    if (filter.trimmed().isEmpty())
        model->setFilterRegularExpression(QRegularExpression());
    else
        model->setFilterRegularExpression(filterRegex(filter, _ui->filterText));
}

void DataFrameTab::applyRowFilter(const QModelIndex& topLeft, const QModelIndex& bottomRight, const QVector<int>& roles) const {
    QTableView* filterView = _ui->filterTable;
    if (filterView == nullptr) return;

    QAbstractItemModel* filterModel = filterView->model();
    if (filterModel == nullptr) return;

    // filter table ONLY has one row
    assert(filterModel->rowCount() == 1);
    assert(filterModel->columnCount() == _ui->dataFrameTable->model()->columnCount());

    DataFrameQtSortModel* dataModel = sortModel();
    if (dataModel) {
        // dataChanged can span multiple columns (e.g. FilterQtModel::clearRow() reports the whole
        // row in one signal) - update every column in range, not just topLeft's. Collect them and
        // apply in one call so the proxy re-filters once rather than once per column.
        QHash<int, QRegularExpression> filters;
        for (int col = topLeft.column(); col <= bottomRight.column(); col++) {
            const QModelIndex index = filterModel->index(topLeft.row(), col);
            const QString text = filterModel->data(index, Qt::DisplayRole).toString().trimmed();
            // each column has its own pattern so the regex can't be hoisted, but blank ones needn't be compiled
            filters.insert(col, text.isEmpty() ? QRegularExpression() : filterRegex(text, filterView));
        }
        dataModel->setColumnFilters(filters);
        resizeAllFilterColumns();
    }
}

// filter scroll position should match data table position
void DataFrameTab::handleDataHorizontalScroll(int position) const {
    _ui->filterTable->horizontalScrollBar()->setValue(position);
}

void DataFrameTab::clearRowFilter() const {
    // filter view
    const QTableView* filterView = _ui->filterTable;
    dtp::FilterQtModel* filterModel = qobject_cast<dtp::FilterQtModel*>(filterView->model());
    if (filterModel != nullptr) filterModel->clearRow();

    // data view
    DataFrameQtSortModel* dataModel = sortModel();
    if (dataModel != nullptr) dataModel->clearFilter();
}

void DataFrameTab::clearQuickFilter() const {
    _ui->filterText->clear();
}

QTableView* DataFrameTab::tableView() const {
    return _ui->dataFrameTable;
}

QTableView* DataFrameTab::filterView() const {
    return _ui->filterTable;
}

QLabel* DataFrameTab::rowLabel() const {
    return _ui->rowText;
}

QLabel* DataFrameTab::columnLabel() const {
    return _ui->columnText;
}

QLabel* DataFrameTab::sumLabel() const {
    return _ui->sumText;
}

QLabel* DataFrameTab::minLabel() const {
    return _ui->minText;
}

QLabel* DataFrameTab::maxLabel() const {
    return _ui->maxText;
}

QLabel* DataFrameTab::meanLabel() const {
    return _ui->meanText;
}

QLabel* DataFrameTab::medianLabel() const {
    return _ui->medianText;
}

QLineEdit* DataFrameTab::quickFilterEdit() const {
    return _ui->filterText;
}

const std::string& DataFrameTab::name() const {
    return _tabName;
}

}  // namespace dtp
