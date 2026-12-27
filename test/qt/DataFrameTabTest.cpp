#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <utility>
#include <vector>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QLayout>
#include <QSettings>
#include <QTableView>

#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "math/Rand.h"
#include "default/DefaultPreference.h"
#include "default/DefaultTheme.h"
#include "qt/DataFrameTab.h"
#include "qt/QtUtil.h"
#include "qt/model/DataFrameQtModel.h"
#include "qt/model/DataFrameQtSortModel.h"
#include "qt/model/FilterQtModel.h"
#include "qt/model/TableUI.h"
#include "qt/FilterTable.h"

using namespace dtp;

namespace {

// data/small.csv: "name","age","value" header, rows serge/58/45.2, kathy/57/11, paul/25/431.123
constexpr int NAME_VIEW_COL = 1;
constexpr int AGE_VIEW_COL = 2;
constexpr int VALUE_VIEW_COL = 3;

struct WiredTab {
    std::unique_ptr<DataFrameTab> tab;
    DataFramePtr df;
};

// Wires a DataFrameTab up the same way FileController::addDataFrameUI() does. The three
// Qt models are parented to the tab widget so they're destroyed automatically with it,
// instead of leaking (QTableView::setModel() does not take ownership of the model).
// processModelAdded() must run last - it connects to whatever model is on filterView() at
// the time it's called, so calling it before filterView()->setModel() wires it to the
// wrong (placeholder) model and applyRowFilter() is never invoked.
WiredTab createWiredTab(const std::string& tabName, DataFramePtr df = loadSmallCsv()) {
    auto tab = std::make_unique<DataFrameTab>(tabName);

    auto* model = new DataFrameQtModel(df, defaultPreferences(), defaultTheme(), tab.get());
    auto* sortModel = new DataFrameQtSortModel(tab.get());
    sortModel->setSourceModel(model);
    tab->tableView()->setModel(sortModel);
    tab->setRows(df->rowCount());
    tab->setColumns(df->columnCount());

    const dtp::FilterTablePtr ft = dtp::filterTable(df->columnNames());
    auto* filter = new dtp::FilterQtModel(ft, tab.get());
    tab->filterView()->setModel(filter);

    tab->processModelAdded();

    return {std::move(tab), df};
}

// DataFrameQtModel loads rows lazily in batches - normally driven by the view's own
// lazy-fetch-on-show/scroll, which never fires without an actual on-screen viewport in
// these headless tests, so force it explicitly wherever a test needs real row data.
void fetchAllRows(QAbstractItemModel* model) {
    while (model->canFetchMore(QModelIndex())) {
        model->fetchMore(QModelIndex());
    }
}

// data/gen3_200.csv: 200 rows - enough that a small viewport can actually scroll, and more than
// DataFrameTab's MIN_ROWS_IN_DATA (40) so navigateToRandom picks a random row
DataFramePtr loadGen3Csv() {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(6);
    meta->setDelimiter(",");
    meta->setColumnType(0, integerColumn);    // id
    meta->setColumnType(1, integerColumn);    // counter
    meta->setColumnType(2, characterColumn);  // name
    meta->setColumnType(3, characterColumn);  // date
    meta->setColumnType(4, realColumn);       // rbc
    meta->setColumnType(5, characterColumn);  // color
    const std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "gen3_200.csv";
    DataFrameLoader dfl(path, meta, stripQuotesPref(), std::make_shared<InputConversion>());
    dfl.spawn(NO_ID);

    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());
    return dfl.dataFrame();
}

// a hidden widget's layout never runs, leaving the table with a 0-height viewport that can't
// scroll - so "show" the tab without putting a window on screen. Also fetches every row, so
// scrolling isn't capped at the first lazy-load batch.
WiredTab createScrollableTab() {
    WiredTab wired = createWiredTab("t", loadGen3Csv());
    fetchAllRows(wired.tab->tableView()->model());
    wired.tab->setAttribute(Qt::WA_DontShowOnScreen);
    wired.tab->resize(800, 300);
    wired.tab->show();
    QApplication::processEvents();
    return wired;
}

// true if the given view row is (at least partly) inside the table's viewport
bool rowVisible(const QTableView* view, int row) {
    const QRect rect = view->visualRect(view->model()->index(row, 0));
    return rect.isValid() && view->viewport()->rect().intersects(rect);
}

}  // namespace

TEST_CASE("DataFrameTab data cells are read-only", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const WiredTab wired = createWiredTab("small");
    QAbstractItemModel* model = wired.tab->tableView()->model();
    fetchAllRows(model);

    const QModelIndex cell = model->index(0, NAME_VIEW_COL);
    REQUIRE(cell.isValid());
    REQUIRE_FALSE(model->flags(cell).testFlag(Qt::ItemIsEditable));
    const QString before = model->data(cell, Qt::DisplayRole).toString();
    REQUIRE_FALSE(before.isEmpty());
    REQUIRE_FALSE(model->setData(cell, "changed"));
    REQUIRE(model->data(cell, Qt::DisplayRole).toString() == before);
}

TEST_CASE("DataFrameTab - name returns the name given at construction", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("my-tab");

    REQUIRE(tab.name() == "my-tab");
}

TEST_CASE("DataFrameTab - tableView and filterView are distinct, non-null", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");

    REQUIRE(tab.tableView() != nullptr);
    REQUIRE(tab.filterView() != nullptr);
    REQUIRE(tab.tableView() != static_cast<QTableView*>(tab.filterView()));
}

TEST_CASE("DataFrameTab - setRows updates the row count label", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");

    tab.setRows(4);

    REQUIRE(tab.rowLabel()->text() == thousandsSeparatorInt(4));
}

TEST_CASE("DataFrameTab - setColumns updates the column count label", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");

    tab.setColumns(3);

    REQUIRE(tab.columnLabel()->text() == thousandsSeparatorInt(3));
}

namespace {
// Points QSettings at a test-only organisation/application, starts and ends with it empty, and
// restores the previous names - all on scope exit, so a failed REQUIRE can't leak state into later tests.
class ScopedTestSettings {
   public:
    ScopedTestSettings() : _oldOrganization(QCoreApplication::organizationName()), _oldApplication(QCoreApplication::applicationName()) {
        QCoreApplication::setOrganizationName("DataTransformProTest");
        QCoreApplication::setApplicationName("DataFrameTabTest");
        QSettings().clear();  // isolate from any state a previous test run left behind
    }

    ~ScopedTestSettings() {
        QSettings().clear();
        QCoreApplication::setOrganizationName(_oldOrganization);
        QCoreApplication::setApplicationName(_oldApplication);
    }

    ScopedTestSettings(const ScopedTestSettings&) = delete;
    ScopedTestSettings& operator=(const ScopedTestSettings&) = delete;
    ScopedTestSettings(ScopedTestSettings&&) = delete;
    ScopedTestSettings& operator=(ScopedTestSettings&&) = delete;

   private:
    QString _oldOrganization;
    QString _oldApplication;
};
}  // namespace

TEST_CASE("DataFrameTab - column widths save and restore round trip", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    const ScopedTestSettings settingsScope;

    WiredTab wired = createWiredTab("save-widths-tab");

    // real dataframe column i lives at view index i+1 - set distinct, recognisable widths
    wired.tab->tableView()->setColumnWidth(1, 111);
    wired.tab->tableView()->setColumnWidth(2, 222);
    wired.tab->tableView()->setColumnWidth(3, 333);

    wired.tab->saveColumnWidths();

    // perturb the widths so restoring is actually observable
    wired.tab->tableView()->setColumnWidth(1, 10);
    wired.tab->tableView()->setColumnWidth(2, 10);
    wired.tab->tableView()->setColumnWidth(3, 10);

    wired.tab->restoreUserModifiedColumnWidths();

    REQUIRE(wired.tab->tableView()->columnWidth(1) == 111);
    REQUIRE(wired.tab->tableView()->columnWidth(2) == 222);
    REQUIRE(wired.tab->tableView()->columnWidth(3) == 333);
}

TEST_CASE("DataFrameTab - determineColumnWidths sizes and mirrors columns", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    wired.tab->determineColumnWidths();

    REQUIRE(wired.tab->tableView()->columnWidth(dtp::ROWNUMBER_COLUMN) > 0);
    for (int col = NAME_VIEW_COL; col <= VALUE_VIEW_COL; ++col) {
        REQUIRE(wired.tab->tableView()->columnWidth(col) > 0);
        REQUIRE(wired.tab->filterView()->columnWidth(col) == wired.tab->tableView()->columnWidth(col));
    }
}

TEST_CASE("DataFrameTab - processModelAdded connects selection and filters", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    // selecting a cell through the real selection model - not calling tableSelectionChanged()
    // directly - proves processModelAdded() connected QItemSelectionModel::selectionChanged
    const QModelIndex kathyAge = wired.tab->tableView()->model()->index(1, AGE_VIEW_COL);
    wired.tab->tableView()->selectionModel()->select(QItemSelection(kathyAge, kathyAge), QItemSelectionModel::ClearAndSelect);

    REQUIRE(wired.tab->sumLabel()->text() == thousandsSeparator(57));

    // editing a filter cell - not calling applyRowFilter() directly - proves processModelAdded()
    // connected the filter model's dataChanged signal
    QAbstractItemModel* filterModel = wired.tab->filterView()->model();
    filterModel->setData(filterModel->index(0, AGE_VIEW_COL), "57", Qt::EditRole);

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == 1);
}

TEST_CASE("DataFrameTab - tableSelectionChanged summarises a single cell", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    // kathy's value cell: 11
    const QModelIndex cell = wired.tab->tableView()->model()->index(1, VALUE_VIEW_COL);
    QItemSelection selected(cell, cell);

    wired.tab->tableSelectionChanged(selected, QItemSelection());

    REQUIRE(wired.tab->sumLabel()->text() == thousandsSeparator(11));
    REQUIRE(wired.tab->minLabel()->text() == thousandsSeparator(11));
    REQUIRE(wired.tab->maxLabel()->text() == thousandsSeparator(11));
    REQUIRE(wired.tab->meanLabel()->text() == thousandsSeparator(11));
    REQUIRE(wired.tab->medianLabel()->text() == thousandsSeparator(11));
}

TEST_CASE("DataFrameTab - tableSelectionChanged summarises a whole column", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    // age column: 58, 57, 25
    QAbstractItemModel* model = wired.tab->tableView()->model();
    QItemSelection selected;
    for (int row = 0; row < 3; ++row) {
        const QModelIndex idx = model->index(row, AGE_VIEW_COL);
        selected.select(idx, idx);
    }

    wired.tab->tableSelectionChanged(selected, QItemSelection());

    REQUIRE(wired.tab->sumLabel()->text() == thousandsSeparator(140));
    REQUIRE(wired.tab->minLabel()->text() == thousandsSeparator(25));
    REQUIRE(wired.tab->maxLabel()->text() == thousandsSeparator(58));
    REQUIRE(wired.tab->meanLabel()->text() == thousandsSeparator(140.0 / 3.0));
    REQUIRE(wired.tab->medianLabel()->text() == thousandsSeparator(57));
}

TEST_CASE("DataFrameTab - tableSelectionChanged recomputes after deselect", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    QAbstractItemModel* model = wired.tab->tableView()->model();
    const QModelIndex sergeAge = model->index(0, AGE_VIEW_COL);  // 58
    const QModelIndex kathyAge = model->index(1, AGE_VIEW_COL);  // 57
    const QModelIndex paulAge = model->index(2, AGE_VIEW_COL);   // 25

    QItemSelection all;
    all.select(sergeAge, sergeAge);
    all.select(kathyAge, kathyAge);
    all.select(paulAge, paulAge);
    wired.tab->tableSelectionChanged(all, QItemSelection());

    // now deselect paul's cell - serge (58) and kathy (57) remain selected
    QItemSelection deselected(paulAge, paulAge);
    wired.tab->tableSelectionChanged(QItemSelection(), deselected);

    REQUIRE(wired.tab->sumLabel()->text() == thousandsSeparator(115));
    REQUIRE(wired.tab->minLabel()->text() == thousandsSeparator(57));
    REQUIRE(wired.tab->maxLabel()->text() == thousandsSeparator(58));
    REQUIRE(wired.tab->meanLabel()->text() == thousandsSeparator(57.5));
    REQUIRE(wired.tab->medianLabel()->text() == thousandsSeparator(57.5));
}

TEST_CASE("DataFrameTab - navigateToStart/Up/Down are safe without a model", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");

    tab.navigateToStart();
    tab.navigateUp();
    tab.navigateDown();

    SUCCEED("must not crash");
}

TEST_CASE("DataFrameTab - navigateToMiddle/End/Random safe without a model", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");

    tab.navigateToMiddle();
    tab.navigateToEnd();
    tab.navigateToRandom();

    SUCCEED("dataframeModel() returns nullptr, so these must return early rather than crash");
}

TEST_CASE("DataFrameTab - navigateToEnd force-loads every row", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == 0);  // nothing fetched yet

    wired.tab->navigateToEnd();

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == static_cast<int>(wired.df->rowCount()));
}

TEST_CASE("DataFrameTab - navigateToMiddle force-loads rows to the middle", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == 0);  // nothing fetched yet

    wired.tab->navigateToMiddle();

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) > 0);
}

TEST_CASE("DataFrameTab - navigateToMiddle is safe with any active filter", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    QAbstractItemModel* model = wired.tab->tableView()->model();

    SECTION("a matching row") {
        wired.tab->applyQuickFilter("kathy");
        wired.tab->navigateToMiddle();
        REQUIRE(model->rowCount(QModelIndex()) == 1);
    }
    SECTION("no matching rows") {
        wired.tab->applyQuickFilter("no-such-value");
        wired.tab->navigateToMiddle();
        REQUIRE(model->rowCount(QModelIndex()) == 0);
    }
}

TEST_CASE("DataFrameTab - navigateToRandom scrolls to the chosen row", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createScrollableTab();
    QTableView* view = wired.tab->tableView();
    const auto rows = static_cast<int>(wired.df->rowCount());
    REQUIRE(view->model()->rowCount() == rows);

    // navigateToRandom draws from the same thread_local engine, so reseeding replays its choice.
    // Pick a seed whose row is past the first screen and before the last 40 rows (which jump to
    // the end instead), so this checks navigateToRandom's own scroll - the engine's output
    // differs between standard libraries, so a fixed seed can't guarantee that.
    unsigned seed = 0;
    int expected = 0;
    do {
        seedRandom(++seed);
        expected = static_cast<int>(randomSize32(static_cast<size32>(rows)));
    } while (expected < 40 || expected >= rows - 40);
    seedRandom(seed);

    wired.tab->navigateToRandom();

    REQUIRE(view->rowAt(0) > 0);
    REQUIRE(rowVisible(view, expected));
}

TEST_CASE("DataFrameTab - navigateDown and navigateUp scroll by three rows", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createScrollableTab();
    QTableView* view = wired.tab->tableView();
    REQUIRE(view->rowAt(0) == 0);

    wired.tab->navigateDown();
    REQUIRE(view->rowAt(0) == 3);

    wired.tab->navigateDown();
    REQUIRE(view->rowAt(0) == 6);

    wired.tab->navigateUp();
    REQUIRE(view->rowAt(0) == 3);

    wired.tab->navigateUp();
    REQUIRE(view->rowAt(0) == 0);

    wired.tab->navigateUp();  // already at the top - stays there
    REQUIRE(view->rowAt(0) == 0);
}

TEST_CASE("DataFrameTab - applyQuickFilter() filters using filterText", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    wired.tab->quickFilterEdit()->setText("kathy");
    wired.tab->applyQuickFilter();

    QAbstractItemModel* model = wired.tab->tableView()->model();
    REQUIRE(model->rowCount(QModelIndex()) == 1);
    REQUIRE(model->index(0, AGE_VIEW_COL).data().toInt() == 57);
}

TEST_CASE("DataFrameTab - applyQuickFilter(QString) ignores filterText", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    wired.tab->applyQuickFilter(QString("58"));

    QAbstractItemModel* model = wired.tab->tableView()->model();
    REQUIRE(model->rowCount(QModelIndex()) == 1);
    REQUIRE(model->index(0, AGE_VIEW_COL).data().toInt() == 58);

    wired.tab->applyQuickFilter(QString(""));  // empty filter shows every row again
    REQUIRE(model->rowCount(QModelIndex()) == 3);
}

TEST_CASE("DataFrameTab - clearQuickFilter clears the filter text field", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    DataFrameTab tab("t");
    tab.quickFilterEdit()->setText("something");

    tab.clearQuickFilter();

    REQUIRE(tab.quickFilterEdit()->text().isEmpty());
}

TEST_CASE("DataFrameTab - applyRowFilter applies the filter row per column", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    QAbstractItemModel* filterModel = wired.tab->filterView()->model();
    filterModel->setData(filterModel->index(0, AGE_VIEW_COL), "57", Qt::EditRole);

    wired.tab->applyRowFilter(filterModel->index(0, AGE_VIEW_COL), filterModel->index(0, AGE_VIEW_COL), {Qt::DisplayRole});

    QAbstractItemModel* dataModel = wired.tab->tableView()->model();
    REQUIRE(dataModel->rowCount(QModelIndex()) == 1);
    REQUIRE(dataModel->index(0, VALUE_VIEW_COL).data().toDouble() == 11);
}

TEST_CASE("DataFrameTab - clearRowFilter restores every dataframe row", "[DataFrameTab]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("t");
    fetchAllRows(wired.tab->tableView()->model());

    QAbstractItemModel* filterModel = wired.tab->filterView()->model();
    filterModel->setData(filterModel->index(0, AGE_VIEW_COL), "57", Qt::EditRole);
    wired.tab->applyRowFilter(filterModel->index(0, AGE_VIEW_COL), filterModel->index(0, AGE_VIEW_COL), {Qt::DisplayRole});
    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == 1);

    wired.tab->clearRowFilter();

    REQUIRE(wired.tab->tableView()->model()->rowCount(QModelIndex()) == 3);
    REQUIRE(filterModel->index(0, AGE_VIEW_COL).data().toString().isEmpty());
}

// DataFrameQtSortModel::sort() compares cached raw cells rather than going through data(). For a
// text column the resulting order must be exactly what QSortFilterProxyModel's own data()-based
// comparison gives; numeric columns compare by value instead, so they're checked explicitly.
TEST_CASE("DataFrameQtSortModel - sort order matches QSortFilterProxyModel", "[DataFrameTab][sort]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    WiredTab wired = createWiredTab("SortTab");
    QAbstractItemModel* sortModel = wired.tab->tableView()->model();
    const auto* proxy = qobject_cast<QSortFilterProxyModel*>(sortModel);
    REQUIRE(proxy != nullptr);
    QAbstractItemModel* source = proxy->sourceModel();
    fetchAllRows(source);

    QSortFilterProxyModel reference;
    reference.setSourceModel(source);

    for (const Qt::SortOrder order : {Qt::AscendingOrder, Qt::DescendingOrder}) {
        sortModel->sort(NAME_VIEW_COL, order);
        reference.sort(NAME_VIEW_COL, order);
        REQUIRE(sortModel->rowCount() == 3);
        for (int r = 0; r < 3; ++r) {
            REQUIRE(sortModel->index(r, NAME_VIEW_COL).data().toString() == reference.index(r, NAME_VIEW_COL).data().toString());
        }
    }

    // numeric columns sort by value - text order would put "431.123" before "45.2"
    const std::vector<std::pair<int, QStringList>> numericColumns = {
        {AGE_VIEW_COL, {"25", "57", "58"}},
        {VALUE_VIEW_COL, {"11", "45.2", "431.123"}},
    };
    for (const auto& [col, ascending] : numericColumns) {
        sortModel->sort(col, Qt::AscendingOrder);
        REQUIRE(sortModel->rowCount() == 3);
        for (int r = 0; r < 3; ++r) REQUIRE(sortModel->index(r, col).data().toString() == ascending[r]);

        sortModel->sort(col, Qt::DescendingOrder);
        for (int r = 0; r < 3; ++r) REQUIRE(sortModel->index(r, col).data().toString() == ascending[2 - r]);
    }

    sortModel->sort(NAME_VIEW_COL, Qt::AscendingOrder);
    REQUIRE(sortModel->index(0, NAME_VIEW_COL).data().toString() == "\"kathy\"");
    REQUIRE(sortModel->index(1, NAME_VIEW_COL).data().toString() == "\"paul\"");
    REQUIRE(sortModel->index(2, NAME_VIEW_COL).data().toString() == "\"serge\"");
}
