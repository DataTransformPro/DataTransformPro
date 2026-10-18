#include "TestRowFilter.h"
#include <iostream>
#include <QTest>

#include "../helper/TableHelper.h"
#include "../../helper/ApplicationHelper.h"
#include "../helper/DataFrameTabHelper.h"
#include "../helper/DataCreator.h"
#include "../helper/TestDataSet.h"
#include "qt/DataFrameTab.h"
#include "../../../src/app/DataTransformPro.h"

TestRowFilter::TestRowFilter(QApplication* app) : _app(app) {
}

void TestRowFilter::initTestCase() {
    _df = createDataFrame1("df1");
    _tab = createDataFrameTab("TestRowFilter", _df);
    QApplication::processEvents();
    _tab->show();  // Make the widget visible

    bool showing = QTest::qWaitForWindowExposed(_tab);
    // dummy code to silence warning in qWaitForWindowExposed about nodiscard - seems to return false but tests work...
    if (!showing) std::cout << std::endl;
}

void TestRowFilter::cleanupTestCase() const {
    _tab->tableView()->model()->deleteLater();
    QApplication::processEvents();
    _tab->deleteLater();
    QApplication::processEvents();
}

// #    name    bsl     age
// 0    serge   4.3     57
// 1    tom     3.9     21
// 2    kathy   5.9     57
// 3    adam    6.5     23
void TestRowFilter::checkRowFilterSingle() const {
    QTableView* filter = _tab->filterView();
    // name column (filter column 1 - filter column 0 is the row-number placeholder)
    filter->model()->setData(filter->model()->index(0, 1), "kathy");

    QVector<int> empty;
    _tab->applyRowFilter(filter->model()->index(0, 1), filter->model()->index(0, 1), empty);

    // check that only serge, kathy row is visible
    checkRowCount(_tab->tableView()->model(), 1);
    _tab->clearRowFilter();
}

// #    name    bsl     age
// 0    serge   4.3     57
// 1    tom     3.9     21
// 2    kathy   5.9     57
// 3    adam    6.5     23
void TestRowFilter::checkRowFilterMultiple() const {
    QTableView* filter = _tab->filterView();
    // age column (filter column 3 - filter column 0 is the row-number placeholder)
    filter->model()->setData(filter->model()->index(0, 3), "57");

    QVector<int> empty;
    _tab->applyRowFilter(filter->model()->index(0, 3), filter->model()->index(0, 3), empty);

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

    _tab->clearRowFilter();
}

#include "TestRowFilter.moc"