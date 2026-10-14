#include <catch2/catch_test_macros.hpp>

#include <fstream>

#include <QTextDocument>

#include "helper/ApplicationHelper.h"
#include "helper/LoadHelper.h"
#include "helper/SamplePluginHelper.h"
#include "helper/ScopedFileCleanup.h"
#include "model/dataframe/ColumnStatistics.h"
#include "worker/ReportGenerator.h"

using namespace dtp;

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

TEST_CASE("ReportGenerator run appends a line per column", "[ReportGenerator]") {
    DataFramePtr df = loadSmallCsv();
    REQUIRE(df->metadata()->isReady());
    ReportGenerator generator(df);

    SingleReportPtr report = generator.run();

    // name is a character column; age and value are numeric. Cells keep their CSV quotes, so "paul" is 6 long
    REQUIRE(report->lines() == 3);
    REQUIRE(report->content().find("name => STR shortest: 6,  longest: 7,  empty: 0,  NA: 0, ") != std::string::npos);
    REQUIRE(report->content().find("age => ") != std::string::npos);
    REQUIRE(report->content().find("median: 57.000000") != std::string::npos);
    REQUIRE(report->content().find("value => ") != std::string::npos);
    REQUIRE(report->content().find("sum: 140.000000, ") != std::string::npos);
}

TEST_CASE("ReportGenerator run reports oldest and newest dates", "[ReportGenerator]") {
    const std::filesystem::path path = std::filesystem::path("temp") / "report_generator_dates.csv";
    const ScopedFileCleanup cleanup{path};
    {
        std::ofstream out(path);
        REQUIRE(out);
        out << "when\n2024-01-05\nNA\n2023-06-01T10:00:00\nnot a date\n2025-12-31\n";
    }

    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    meta->setColumnType(0, dateColumn);

    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, stripQuotesPref(), input);
    dfl.spawn(NO_ID);
    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());

    ReportGenerator generator(dfl.dataFrame());
    SingleReportPtr report = generator.run();

    REQUIRE(report->lines() == 1);
    // the unparsable cell is skipped rather than becoming the oldest date
    REQUIRE(report->content().find("when => Date oldest: 2023-06-01T10:00:00,  newest: 2025-12-31T00:00:00,  NA: 1, ") != std::string::npos);
}

TEST_CASE("ReportGenerator run reports category labels with counts and percentages", "[ReportGenerator]") {
    DataFrameMetadataPtr meta = std::make_shared<DataFrameMetadata>(1);
    meta->setDelimiter(",");
    meta->setColumnType(0, categoryColumn);

    // flavour: chocolate x4, vanilla x3, strawberry x2
    const std::filesystem::path path = std::filesystem::path(REPO_DIR) / "data" / "category_only.csv";
    InputConversionPtr input = std::make_shared<InputConversion>();
    DataFrameLoader dfl(path, meta, stripQuotesPref(), input);
    dfl.spawn(NO_ID);
    waitForLoad(dfl);
    REQUIRE(!dfl.loadFailed());

    ReportGenerator generator(dfl.dataFrame());
    SingleReportPtr report = generator.run();

    REQUIRE(report->lines() == 1);
    REQUIRE(report->content().find("flavour => CAT categories: 3,  NA: 0, ") != std::string::npos);
    REQUIRE(report->content().find("chocolate: 4 (44.") != std::string::npos);
    REQUIRE(report->content().find("vanilla: 3 (33.") != std::string::npos);
    REQUIRE(report->content().find("strawberry: 2 (22.") != std::string::npos);
}

TEST_CASE("ReportGenerator run fills the plugin file report", "[ReportGenerator]") {
    DataFramePtr df = loadSmallCsv();
    ReportGenerator generator(df);

    generator.run();
    const api::FileReport& fileReport = generator.fileReport();

    REQUIRE(fileReport.path.endsWith("small.csv"));
    REQUIRE(fileReport.rows == 3);
    REQUIRE(fileReport.columns == 3);
    REQUIRE(fileReport.data.size() == 3);

    const api::ColumnReport& age = fileReport.data[1];
    REQUIRE(age.name == "age");
    REQUIRE(age.position == 1);
    REQUIRE(age.type == columnTypeToQString(integerColumn));
    REQUIRE(age.data.value("median") == "57.000000");
    REQUIRE(age.data.value("sum") == "140.000000");

    const api::ColumnReport& name = fileReport.data[0];
    REQUIRE(name.type == columnTypeToQString(characterColumn));
    REQUIRE(name.data.value("shortest") == "6");
}

#ifdef DTP_OSX
TEST_CASE("ReportGenerator file report fills a sample report plugin document", "[ReportGenerator][SamplePlugins]") {
    // So plugin path is resolved correctly to application's run directory
    const std::shared_ptr<QApplication> app = createTestApplicationShared();
    PluginLibrary library(samplePluginPath());
    REQUIRE(library.load());
    auto* plugin = library.plugin<api::ReportPluginInterface>();
    REQUIRE(plugin != nullptr);

    ReportGenerator generator(loadSmallCsv());
    generator.run();
    QTextDocument document;
    plugin->createReport(generator.fileReport(), document);

    const QString text = document.toPlainText();
    REQUIRE(text.contains("small.csv"));
    REQUIRE(text.contains("3 rows, 3 columns"));
    REQUIRE(text.contains("median: 57.000000"));
}
#endif
