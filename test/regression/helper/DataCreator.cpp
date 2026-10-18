#include "DataCreator.h"

#include <filesystem>
#include <fstream>

#include "SampleData.h"
#include "TestDataSet.h"
#include "core/Preference.h"
#include "model/dataframe/Column.h"

static dtp::UserPreferenceListPtr stripQuotesPref() {
    dtp::UserPreferenceListPtr prefList = std::make_shared<dtp::UserPreferenceList>();

    // strip quotes option
    dtp::UserPreferencePtr pref = std::make_shared<dtp::UserPreference>(dtp::PREF_FIELD_STRIP_QUOTES, dtp::PREF_CAT_DATA_PROCESS, "strip quotes from data",
                                                                        dtp::UserPreferenceType::Boolean);
    pref->setValue(true);
    prefList->addPreference(pref);

    // field delim
    dtp::UserPreferencePtr pref2 =
        std::make_shared<dtp::UserPreference>(dtp::PREF_FIELD_DELIM, dtp::PREF_CAT_DATA_PROCESS, "field delimiter", dtp::UserPreferenceType::String);
    pref2->setValue(",");
    prefList->addPreference(pref2);
    return prefList;
}

dtp::DataFramePtr createDataFrame1(const char* name) {
    return createDataFrame1(std::string(name));
}

// DataFrame is backed by a MemoryMap, so the sample rows are written to a CSV file and loaded from there
dtp::DataFramePtr createDataFrame1(const std::string& name) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / (name + ".csv");
    {
        std::ofstream out(path);
        // NEVER INCLUDE ROW ID in DF
        out << "name,bsl,age\n";
        for (size_t i = 0; i < sampleName4.size(); i++) {
            out << sampleName4[i] << ',' << sampleBloodSugar4[i] << ',' << sampleAge4[i] << '\n';
        }
    }

    dtp::DataFrameMetadataPtr meta = std::make_shared<dtp::DataFrameMetadata>(3);
    meta->setDelimiter(",");
    meta->setColumnType(0, dtp::characterColumn);  // name
    meta->setColumnType(1, dtp::realColumn);       // bsl
    meta->setColumnType(2, dtp::integerColumn);    // age

    dtp::DataFramePtr df = std::make_shared<dtp::DataFrame>(path, stripQuotesPref());
    df->setMetadata(meta);
    df->load();
    return df;
}
