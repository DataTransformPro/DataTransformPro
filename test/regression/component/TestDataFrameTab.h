#ifndef TESTQTOTHER_H
#define TESTQTOTHER_H

#include "qt/DataFrameTab.h"
#include "qt/model/DataFrameQtSortModel.h"

class TestDataFrameTab : public QObject {
    Q_OBJECT

    dtp::DataFramePtr _df;
    QApplication* _app;
    dtp::DataFrameTab* _tab;

   public:
    TestDataFrameTab(QApplication* app);

   private slots:

    void initTestCase();

    void cleanupTestCase() const;

    void checkRowColumnCounts() const;

    void checkSelectedColumnStats() const;

    void checkSelectedCellStats() const;

    void checkQuickFilter() const;

    void checkQuickFilterRowData() const;

    void checkRowFilterSingle() const;
};

#endif