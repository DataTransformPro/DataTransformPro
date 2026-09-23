#include "DataCreator.h"

#include "SampleData.h"
#include "TestDataSet.h"
#include "core/Preference.h"

static UserPreferenceListPtr stripQuotesPref() {
    UserPreferenceListPtr prefList = std::make_shared<UserPreferenceList>();

    // strip quotes option
    UserPreferencePtr pref =
        std::make_shared<UserPreference>(PREF_FIELD_STRIP_QUOTES, PREF_CAT_DATA_PROCESS, "strip quotes from data", UserPreferenceType::Boolean);
    pref->setValue(true);
    prefList->addPreference(pref);

    // field delim
    UserPreferencePtr pref2 = std::make_shared<UserPreference>(PREF_FIELD_DELIM, PREF_CAT_DATA_PROCESS, "field delimiter", UserPreferenceType::String);
    pref2->setValue(",");
    prefList->addPreference(pref2);
    return prefList;
}

// we create rownum to simulate DF on screen, which enables filtering to work, as it excludes
// the first row which is the row number
RowPtr createRow(int cols, const std::string& name, double bsl, int age) {
    RowPtr row = std::make_shared<Row>(cols);
    row->set(0, name);
    row->set(1, bsl);
    row->set(2, age);
    return row;
}

DataFramePtr createDataFrame1(const char* name) {
    return createDataFrame1(std::string(name));
}

DataFramePtr createDataFrame1(const std::string& name) {
    UserPreferenceListPtr prefs = stripQuotesPref();
    DataFramePtr df = std::make_shared<DataFrame>(std::string(name), prefs);

    // NEVER INCLUDE ROW ID in DF
    std::vector<std::string> headers = {"name", "bsl", "age"};
    df->setHeader(headers);
    RowPtr row1 = createRow(headers.size(), sampleName4[0], sampleBloodSugar4[0], sampleAge4[0]);
    df->addRow(row1);
    RowPtr row2 = createRow(headers.size(), sampleName4[1], sampleBloodSugar4[1], sampleAge4[1]);
    df->addRow(row2);
    RowPtr row3 = createRow(headers.size(), sampleName4[2], sampleBloodSugar4[2], sampleAge4[2]);
    df->addRow(row3);
    RowPtr row4 = createRow(headers.size(), sampleName4[3], sampleBloodSugar4[3], sampleAge4[3]);
    df->addRow(row4);

    return df;
}