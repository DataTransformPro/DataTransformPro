#include "TestDataFrameTab.h"

#include <iostream>
#include <QTest>

#include "../helper/FieldHelper.h"
#include "../helper/TableHelper.h"
#include "../../helper/ApplicationHelper.h"
#include "../helper/DataFrameTabHelper.h"
#include "../helper/DataCreator.h"
#include "../helper/TestDataSet.h"
#include "qt/DataFrameTab.h"
#include "../../../src/app/DataTransformPro.h"

TestDataFrameTab::TestDataFrameTab(QApplication* app) : _df(nullptr), _app(app), _tab(nullptr) {
}

void TestDataFrameTab::initTestCase() {

    _df = createDataFrame1("df1");
    _tab = createDataFrameTab("tab1", _df);

    _tab->show();  // Make the widget visible

    bool showing = QTest::qWaitForWindowExposed(_tab);
    // dummy code to silence warning in qWaitForWindowExposed about nodiscard - seems to return false but tests work...
    if (!showing) std::cout << std::endl;
}

void TestDataFrameTab::cleanupTestCase() const {
    _tab->tableView()->model()->deleteLater();
    QApplication::processEvents();
    _tab->deleteLater();
    QApplication::processEvents();
}

void TestDataFrameTab::checkRowColumnCounts() const {
    QLabel* rows = _tab->rowLabel();
    QLabel* columns = _tab->columnLabel();

    QCOMPARE(4, asInt(rows));
    QCOMPARE(3, asInt(columns));
}

// #    name    bsl     age
// 1    serge   4.3*    57
// 2    tom     3.9*    21
// 3    kathy   5.9*    57
// 4    adam    6.5*    23
void TestDataFrameTab::checkSelectedColumnStats() const {
    // BSL column (view column 2 - view column 0 is the row-number column)
    selectColumn(_tab->tableView(), 2);

    QLabel* sum = _tab->sumLabel();
    QCOMPARE(asDouble(sum), sampleBloodSugar4.sum);

    QLabel* min = _tab->minLabel();
    QCOMPARE(asDouble(min), sampleBloodSugar4.min);

    QLabel* max = _tab->maxLabel();
    QCOMPARE(asDouble(max), sampleBloodSugar4.max);

    QLabel* mean = _tab->meanLabel();
    QCOMPARE(asDouble(mean), sampleBloodSugar4.mean);

    QLabel* median = _tab->medianLabel();
    QCOMPARE(asDouble(median), sampleBloodSugar4.median);
}

// #    name    bsl     age
// 1    serge   4.3*    57
// 2    tom     3.9*    21
// 3    kathy   5.9     57
// 4    adam    6.5     23
void TestDataFrameTab::checkSelectedCellStats() const {
    // select BSL cells 1 and 2 (view column 2 - view column 0 is the row-number column)
    selectRange(_tab->tableView(), 2, 0, 2, 1);

    QLabel* sum = _tab->sumLabel();
    QCOMPARE(asDouble(sum), sampleBloodSugar4[0] + sampleBloodSugar4[1]);

    QLabel* min = _tab->minLabel();
    QCOMPARE(asDouble(min), std::min({sampleBloodSugar4[0], sampleBloodSugar4[1]}));

    QLabel* max = _tab->maxLabel();
    QCOMPARE(asDouble(max), std::max({sampleBloodSugar4[0], sampleBloodSugar4[1]}));

    QLabel* mean = _tab->meanLabel();
    QCOMPARE(asDouble(mean), calculateMean({sampleBloodSugar4[0], sampleBloodSugar4[1]}));

    QLabel* median = _tab->medianLabel();
    QCOMPARE(asDouble(median), calculateMedian({sampleBloodSugar4[0], sampleBloodSugar4[1]}));
}

// #    name    bsl     age
// 1    serge   4.3     57
// 2    tom     3.9     21
// 3    kathy   5.9     57
// 4    adam    6.5     23
void TestDataFrameTab::checkQuickFilter() const {
    setTextKeyPress(_tab->quickFilterEdit(), "kathy", Qt::Key_Return);

    // check that only kathy row is visible
    checkRowCount(_tab->tableView()->model(), 1);
}

// #    name    bsl     age
// 0    serge   4.3     57
// 1    tom     3.9     21
// 2    kathy   5.9     57
// 3    adam    6.5     23
void TestDataFrameTab::checkQuickFilterRowData() const {
    setTextKeyPress(_tab->quickFilterEdit(), "57", Qt::Key_Return);

    // check that only serge, kathy row is visible
    checkRowCount(_tab->tableView()->model(), 2);

    // rows stay in file order: serge (row 0) before kathy (row 2)
    std::vector<QVariant> serge = rowData(_tab->tableView(), 0);
    std::vector<QVariant> kathy = rowData(_tab->tableView(), 1);

    // kathy (index 0 is the row-number column)
    QCOMPARE(sampleName4[2], kathy[1].toString());
    QCOMPARE(sampleBloodSugar4[2], kathy[2].toDouble());
    QCOMPARE(sampleAge4[2], kathy[3].toInt());

    // serge
    QCOMPARE(sampleName4[0], serge[1].toString());
    QCOMPARE(sampleBloodSugar4[0], serge[2].toDouble());
    QCOMPARE(sampleAge4[0], serge[3].toInt());
}

// #    name    bsl     age
// 0    serge   4.3     57
// 1    tom     3.9     21
// 2    kathy   5.9     57
// 3    adam    6.5     23
void TestDataFrameTab::checkRowFilterSingle() const {
    // remove the "57" quick filter left by checkQuickFilterRowData
    _tab->clearQuickFilter();
    _tab->applyQuickFilter();

    QTableView* filter = _tab->filterView();

    // name column (filter column 1 - filter column 0 is the row-number placeholder)
    filter->model()->setData(filter->model()->index(0, 1), "kathy");
    QApplication::processEvents();

    // check that only kathy row is visible
    checkRowCount(_tab->tableView()->model(), 1);
    _tab->clearRowFilter();

    //
    // QAbstractItemModel *model = _tab->tableView()->model();
    // int rows = model->rowCount();
    // // check that only serge, kathy row is visible
    // QCOMPARE(2, rows);
    //
    // std::vector<QVariant> kathy = rowData(_tab->tableView(), 0);
    // std::vector<QVariant> serge = rowData(_tab->tableView(), 1);
    //
    // // kathy
    // QCOMPARE(sampleName4[2], kathy[0].toString());
    // QCOMPARE(sampleBloodSugar4[2], kathy[1].toDouble());
    // QCOMPARE(sampleAge4[2], kathy[2].toInt());
    //
    // // serge
    // QCOMPARE(sampleName4[0], serge[0].toString());
    // QCOMPARE(sampleBloodSugar4[0], serge[1].toDouble());
    // QCOMPARE(sampleAge4[0], serge[2].toInt());
}

#include "TestDataFrameTab.moc"