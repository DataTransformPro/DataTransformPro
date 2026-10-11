#include "ReportGenerator.h"

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ReportGenerator", LOG_FILE());

ReportGenerator::ReportGenerator(const DataFramePtr& dataframe) : _dataframe(dataframe) {
}

const Id& ReportGenerator::id() const {
    return _id;
}

SingleReportPtr ReportGenerator::run() {
    logger->info("ReportGenerator started for dataframe: {}", _dataframe->name());

    SingleReportPtr report = std::make_shared<SingleReport>(_dataframe->name());
    logger->info("ReportGenerator completed");
    return report;
}

void ReportGenerator::processNewNumericStatistics(const SingleReportPtr& report, const NumericStatisticsPtr& stats) {
    logger->info("processNewNumericStatistics {}", stats->columnName);
    std::string reportD;
    reportD = stats->columnName + " => ";
    appendRealProperty(reportD, "min", stats->min);
    appendRealProperty(reportD, "max", stats->max);
    appendRealProperty(reportD, "mean", stats->mean);
    appendRealProperty(reportD, "median", stats->median);
    report->appendLine(reportD);
}

void ReportGenerator::processNewStringStatistics(const SingleReportPtr& report, const StringStatisticsPtr& stats) {
    logger->info("processNewStringStatistics {}", stats->columnName);
    std::string reportD;
    reportD = stats->columnName + " => STR";
    report->appendLine(reportD);
}

void ReportGenerator::processNewCategoryStatistics(const SingleReportPtr& report, const CategoryStatisticsPtr& stats) {
    logger->info("processNewCategoryStatistics {}", stats->columnName);
    std::string reportD;
    reportD = stats->columnName + " => CAT";
    report->appendLine(reportD);
}

void ReportGenerator::processNewDateStatistics(const SingleReportPtr& report, const DateStatisticsPtr& stats) {
    logger->info("processNewDateStatistics {}", stats->columnName);
    std::string reportD;
    reportD = stats->columnName + " => Date";
    report->appendLine(reportD);
}

void ReportGenerator::appendRealProperty(std::string& report, const std::string& property, double value) {
    report += " " + property + ": " + std::to_string(value) + ", ";
}

}  // namespace dtp
