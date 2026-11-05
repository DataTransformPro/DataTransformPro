#include "DataFrameTabHelper.h"

#include "default/DefaultTheme.h"
#include "qt/FilterTable.h"
#include "qt/model/TableUI.h"
#include "qt/model/DataFrameQtSortModel.h"
#include "qt/model/FilterQtModel.h"

#include <QApplication>

dtp::DataFrameTab* createDataFrameTab(const char* tabTitle, const dtp::DataFramePtr& df) {
    return createDataFrameTab(std::string(tabTitle), df);
}

// TODO fix this
// this is copied from FileController::addDataFrameUI(DataFrameLoaderPtr loader)
static dtp::DataFrameTab* createDataFrameTab(const std::string& tabTitle, const dtp::DataFramePtr& df, const dtp::UserPreferenceListPtr& userPreferenceList) {
    dtp::DataFrameTab* dft = new dtp::DataFrameTab(tabTitle);
    dtp::DataFrameQtModel* model = new dtp::DataFrameQtModel(df, userPreferenceList, dtp::defaultTheme());
    dtp::DataFrameQtSortModel* sortedModel = new dtp::DataFrameQtSortModel();
    sortedModel->setSourceModel(model);
    sortedModel->setSortRole(Qt::InitialSortOrderRole);
    dft->tableView()->setModel(sortedModel);
    dft->tableView()->setSortingEnabled(true);
    dft->setRows(df->rowCount());
    dft->setColumns(df->columnCount());

    // filter table - single row
    const dtp::FilterTablePtr ft = dtp::filterTable(df->columnNames());
    dtp::FilterQtModel* filter = new dtp::FilterQtModel(ft);
    QTableView* filterView = dft->filterView();
    filterView->setModel(filter);

    // must follow filterView()->setModel() - it connects to whatever filter model is set at the time
    dft->processModelAdded();

    QApplication::processEvents();
    return dft;
}