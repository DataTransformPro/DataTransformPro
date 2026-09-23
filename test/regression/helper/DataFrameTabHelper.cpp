#include "DataFrameTabHelper.h"

#include "core/Preference.h"
#include "model/UserPreference.h"
#include "model/UserPreferenceList.h"
#include "qt/model/DataFrameQtSortModel.h"
#include "qt/model/FilterQtModel.h"

#include <QApplication>

DataFrameTab* createDataFrameTab(const char* tabTitle, const DataFramePtr& df) {
    return createDataFrameTab(std::string(tabTitle), df);
}

// display colours DataFrameQtModel::generateColorCache() looks up - defaults match tool/CreateUserPreferenceJson.cpp
static UserPreferenceListPtr displayPreferences() {
    UserPreferenceListPtr list = std::make_shared<UserPreferenceList>();
    constexpr std::vector<std::string> uiDomains = {"colour", "UI", "display"};

    list->addPreference(std::make_shared<UserPreference>(PREF_FIELD_COLOUR_BOOL, PREF_CAT_DISPLAY, "Boolean variable colour", "#2a3cb5", uiDomains,
                                                         UserPreferenceType::Colour));
    list->addPreference(std::make_shared<UserPreference>(PREF_FIELD_COLOUR_CATEGORY, PREF_CAT_DISPLAY, "Categorical variable colour", "#1c6b1c", uiDomains,
                                                         UserPreferenceType::Colour));
    list->addPreference(
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_INT, PREF_CAT_DISPLAY, "Integer variable colour", "#6b6b67", uiDomains, UserPreferenceType::Colour));
    list->addPreference(
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_REAL, PREF_CAT_DISPLAY, "Real variable colour", "#6b6b67", uiDomains, UserPreferenceType::Colour));
    list->addPreference(std::make_shared<UserPreference>(PREF_FIELD_COLOUR_ROWNUM, PREF_CAT_DISPLAY, "Row Index variable colour", "#89ab8e", uiDomains,
                                                         UserPreferenceType::Colour));
    list->addPreference(std::make_shared<UserPreference>(PREF_FIELD_COLOUR_STRING, PREF_CAT_DISPLAY, "String variable colour", "#ab2cab", uiDomains,
                                                         UserPreferenceType::Colour));
    list->addPreference(
        std::make_shared<UserPreference>(PREF_FIELD_COLOUR_DATE, PREF_CAT_DISPLAY, "Date variable colour", "#6c30b8", uiDomains, UserPreferenceType::Colour));
    return list;
}

// TODO fix this
// this is copied from FileController::addDataFrameUI(DataFrameLoaderPtr loader)
DataFrameTab* createDataFrameTab(const std::string& tabTitle, const DataFramePtr& df) {
    DataFrameTab* dft = new DataFrameTab(tabTitle);
    DataFrameQtModel* model = new DataFrameQtModel(df, displayPreferences());
    DataFrameQtSortModel* sortedModel = new DataFrameQtSortModel();
    sortedModel->setSourceModel(model);
    sortedModel->setSortRole(Qt::InitialSortOrderRole);
    dft->tableView()->setModel(sortedModel);
    dft->tableView()->setSortingEnabled(true);
    dft->setRows(df->rowCount());
    dft->setColumns(df->columnCount());
    dft->processModelAdded();
    QApplication::processEvents();

    // filter table - single row
    FilterTablePtr filterTable = df->filterTable();
    FilterQtModel* filter = new FilterQtModel(filterTable);
    QTableView* filterView = dft->filterView();
    filterView->setModel(filter);

    QApplication::processEvents();
    return dft;
}