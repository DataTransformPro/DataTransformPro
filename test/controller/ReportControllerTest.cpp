#include <catch2/catch_test_macros.hpp>

#include "controller/FileController.h"
#include "controller/ReportController.h"
#include "helper/ApplicationHelper.h"
#include "helper/PreferenceHelper.h"
#include "model/dataframe/DataFrame.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

TEST_CASE("ReportController - initializeUI throws when the tree is null", "[ReportController]") {
    FileController files;
    ReportController reports(files);

    REQUIRE_THROWS_AS(reports.initializeUI(nullptr), std::invalid_argument);
}

TEST_CASE("ReportController - generateReportRequested handles known and unknown dataframes", "[ReportController]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    FileController files;
    WorkspaceTree tree;
    ReportController reports(files);
    reports.initializeUI(&tree);
    DataFramePtr df = std::make_shared<DataFrame>("orders", standardPreferences());
    files.workspace()->addDataFrame(df);

    REQUIRE_NOTHROW(emit tree.generateReportRequested(df->id()));
    REQUIRE_NOTHROW(emit tree.generateReportRequested("no-such-dataframe"));
}
