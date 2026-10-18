#ifndef TESTROWFILTER_H
#define TESTROWFILTER_H

#include "qt/DataFrameTab.h"
#include "qt/model/DataFrameQtSortModel.h"

class TestRowFilter : public QObject {
    Q_OBJECT

    dtp::DataFramePtr _df;
    QApplication* _app;
    dtp::DataFrameTab* _tab;

   public:
    TestRowFilter(QApplication* app);

   private slots:

    void initTestCase();

    void cleanupTestCase() const;

    void checkRowFilterSingle() const;

    void checkRowFilterMultiple() const;

   private:
    TestRowFilter(const TestRowFilter&) = delete;

    TestRowFilter(const TestRowFilter&&) = delete;

    TestRowFilter& operator=(const TestRowFilter&) = delete;

    TestRowFilter& operator=(const TestRowFilter&&) = delete;
};

#endif