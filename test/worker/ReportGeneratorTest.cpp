#include <catch2/catch_test_macros.hpp>

#include "model/dataframe/ColumnStatistics.h"
#include "worker/ReportGenerator.h"

using namespace dtp;

// ReportGenerator::run() currently has its per-column loop stubbed out, so these tests
// exercise the statistics slots that run() is meant to dispatch to.
TEST_CASE("ReportGenerator string statistics appends a STR line", "[ReportGenerator]") {
    SingleReportPtr report = std::make_shared<SingleReport>("r");
    auto stats = std::make_shared<StringStatistics>();
    stats->columnName = "name";

    ReportGenerator::processNewStringStatistics(report, stats);

    REQUIRE(report->lines() == 1);
    REQUIRE(report->content().find("name => STR") != std::string::npos);
}

TEST_CASE("ReportGenerator category statistics appends a CAT line", "[ReportGenerator]") {
    ReportGenerator generator(nullptr);
    SingleReportPtr report = std::make_shared<SingleReport>("r");
    auto stats = std::make_shared<CategoryStatistics>();
    stats->columnName = "color";

    generator.processNewCategoryStatistics(report, stats);

    REQUIRE(report->lines() == 1);
    REQUIRE(report->content().find("color => CAT") != std::string::npos);
}
