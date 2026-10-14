#include "ReportGenerator.h"

#include <cmath>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "ColumnStatisticsCalculator.h"
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ReportGenerator", LOG_FILE());

ReportGenerator::ReportGenerator(const DataFramePtr& dataframe) : _dataframe(dataframe) {
}

const Id& ReportGenerator::id() const {
    return _id;
}

const api::FileReport& ReportGenerator::fileReport() const {
    return _fileReport;
}

SingleReportPtr ReportGenerator::run() {
    logger->info("ReportGenerator started for dataframe: {}", _dataframe->name());

    SingleReportPtr report = std::make_shared<SingleReport>(_dataframe->name());
    _fileReport = api::FileReport{};
    _fileReport.path = QString::fromStdString(_dataframe->filePath().string());
    const DataFrameMetadataPtr meta = _dataframe->metadata();
    if (meta == nullptr || !meta->isReady()) {
        logger->error("ReportGenerator metadata not ready for dataframe: {}", _dataframe->name());
        return report;
    }
    // only once loaded - an unloaded dataframe has no data to count
    _fileReport.rows = static_cast<unsigned>(_dataframe->rowCount());
    _fileReport.columns = static_cast<unsigned>(_dataframe->columnCount());

    const size64 columns = _dataframe->columnCount();
    for (size64 column = 0; column < columns; column++) {
        try {
            const ColumnType type = meta->columnType(column);
            if (type == integerColumn || type == realColumn) {
                const NumericStatisticsPtr stats = calculateNumericStatistics(*_dataframe, column, type);
                processNewNumericStatistics(report, stats);
                appendColumnReport(column, type, numericProperties(*stats));
            } else if (type == categoryColumn) {
                const CategoryStatisticsPtr stats = calculateCategoryStatistics(*_dataframe, column);
                processNewCategoryStatistics(report, stats);
                appendColumnReport(column, type, categoryProperties(*stats));
            } else if (type == characterColumn) {
                const StringStatisticsPtr stats = calculateStringStatistics(*_dataframe, column);
                processNewStringStatistics(report, stats);
                appendColumnReport(column, type, stringProperties(*stats));
            } else if (type == dateColumn) {
                const DateStatisticsPtr stats = calculateDateStatistics(*_dataframe, column);
                processNewDateStatistics(report, stats);
                appendColumnReport(column, type, dateProperties(*stats));
            } else
                logger->debug("ReportGenerator has no statistics for the type of column {} in dataframe {}", column, _dataframe->name());
        } catch (const std::exception& e) {
            logger->error("ReportGenerator failed on dataframe {} column {} - {}", _dataframe->name(), column, e.what());
        }
    }
    logger->info("ReportGenerator completed");
    return report;
}

void ReportGenerator::processNewNumericStatistics(const SingleReportPtr& report, const NumericStatisticsPtr& stats) {
    logger->info("processNewNumericStatistics {}", stats->columnName);
    appendLine(report, stats->columnName + " => ", numericProperties(*stats));
}

void ReportGenerator::processNewStringStatistics(const SingleReportPtr& report, const StringStatisticsPtr& stats) {
    logger->info("processNewStringStatistics {}", stats->columnName);
    appendLine(report, stats->columnName + " => STR", stringProperties(*stats));
}

void ReportGenerator::processNewCategoryStatistics(const SingleReportPtr& report, const CategoryStatisticsPtr& stats) {
    logger->info("processNewCategoryStatistics {}", stats->columnName);
    appendLine(report, stats->columnName + " => CAT", categoryProperties(*stats));
}

void ReportGenerator::processNewDateStatistics(const SingleReportPtr& report, const DateStatisticsPtr& stats) {
    logger->info("processNewDateStatistics {}", stats->columnName);
    appendLine(report, stats->columnName + " => Date", dateProperties(*stats));
}

ReportGenerator::Properties ReportGenerator::numericProperties(const NumericStatistics& stats) {
    Properties properties;
    appendRealProperty(properties, "min", stats.min);
    appendRealProperty(properties, "max", stats.max);
    appendRealProperty(properties, "mean", stats.mean);
    appendRealProperty(properties, "median", stats.median);
    appendRealProperty(properties, "sum", stats.sum);
    return properties;
}

ReportGenerator::Properties ReportGenerator::stringProperties(const StringStatistics& stats) {
    Properties properties;
    appendProperty(properties, "shortest", std::to_string(stats.shortest));
    appendProperty(properties, "longest", std::to_string(stats.longest));
    appendProperty(properties, "empty", std::to_string(stats.emptyCount));
    appendProperty(properties, "NA", std::to_string(stats.naCount));
    std::string common;
    for (const CountedItem<std::string>& item : stats.commonValues) {
        if (!common.empty()) common += "; ";
        common += item.toString();
    }
    appendProperty(properties, "common", common);
    return properties;
}

ReportGenerator::Properties ReportGenerator::categoryProperties(const CategoryStatistics& stats) {
    Properties properties;
    appendProperty(properties, "categories", std::to_string(stats.categories));
    appendProperty(properties, "NA", std::to_string(stats.naCount));
    // labels, labelCounts and labelPercentages are parallel, highest count first
    for (size_t i = 0; i < stats.labels.size() && i < stats.labelCounts.size() && i < stats.labelPercentages.size(); i++)
        appendProperty(properties, stats.labels[i], std::to_string(stats.labelCounts[i]) + " (" + std::to_string(stats.labelPercentages[i]) + "%)");
    return properties;
}

ReportGenerator::Properties ReportGenerator::dateProperties(const DateStatistics& stats) {
    Properties properties;
    appendProperty(properties, "oldest", dateText(stats.oldestDate));
    appendProperty(properties, "newest", dateText(stats.newestDate));
    appendProperty(properties, "NA", std::to_string(stats.naCount));
    return properties;
}

void ReportGenerator::appendColumnReport(size64 column, ColumnType type, const Properties& properties) {
    api::ColumnReport columnReport;
    columnReport.name = QString::fromStdString(_dataframe->columnName(column));
    columnReport.position = static_cast<unsigned>(column);
    columnReport.type = columnTypeToQString(type);
    // QMap - a later property with the same name (e.g. a category label "NA") replaces the earlier one
    for (const auto& [property, value] : properties)
        columnReport.data.insert(QString::fromStdString(property), QString::fromStdString(value));
    _fileReport.data.push_back(columnReport);
}

void ReportGenerator::appendLine(const SingleReportPtr& report, const std::string& prefix, const Properties& properties) {
    std::string line = prefix;
    for (const auto& [property, value] : properties) line += " " + property + ": " + value + ", ";
    report->appendLine(line);
}

// "-" for a value no algorithm produced (DTP_DOUBLE_UNDEFINED is NaN), e.g. an all-NA column
void ReportGenerator::appendRealProperty(Properties& properties, const std::string& property, double value) {
    appendProperty(properties, property, std::isnan(value) ? "-" : std::to_string(value));
}

void ReportGenerator::appendProperty(Properties& properties, const std::string& property, const std::string& value) {
    properties.emplace_back(property, value);
}

std::string ReportGenerator::dateText(const QDateTime& date) {
    if (!date.isValid()) return "?";
    return date.toString(Qt::ISODate).toStdString();
}

}  // namespace dtp
