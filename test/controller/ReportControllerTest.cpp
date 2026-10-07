#include <catch2/catch_test_macros.hpp>

#include "controller/FileController.h"
#include "controller/ReportController.h"
#include "helper/ApplicationHelper.h"
#include "helper/PreferenceHelper.h"
#include "helper/SamplePluginHelper.h"
#include "model/dataframe/DataFrame.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

TEST_CASE("ReportController - initializeUI throws when the tree is null", "[ReportController]") {
    FileController files;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.initializeUI(nullptr), std::invalid_argument);
}

TEST_CASE("ReportController - setPluginLibrary throws when the library is null", "[ReportController]") {
    FileController files;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.setPluginLibrary(nullptr), std::invalid_argument);
}

TEST_CASE("ReportController - generateReportRequested handles known and unknown dataframes", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    ReportController reports(files);
    reports.initializeUI(&tree);
    // generateReport() requires a plugin library; the sample report plugins stand in for the real ones
    auto library = std::make_shared<PluginLibrary>(samplePluginPath());
    REQUIRE(library->load());
    reports.setPluginLibrary(library);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    REQUIRE_NOTHROW(emit tree.generateReportRequested(df->id()));
    REQUIRE_NOTHROW(emit tree.generateReportRequested("no-such-dataframe"));
}
