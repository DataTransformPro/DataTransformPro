#include "ReportGenerator.h"

#include <unordered_map>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"
#include "math/CategoryAlgorithm.h"
#include "math/DateAlgorithm.h"
#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/StringAlgorithm.h"
#include "math/SumAlgorithm.h"
#include "model/dataframe/NumericRowVisitor.h"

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
                const NumericStatisticsPtr stats = numericStatistics(column);
                processNewNumericStatistics(report, stats);
                appendColumnReport(column, type, numericProperties(*stats));
            } else if (type == categoryColumn) {
                const CategoryStatisticsPtr stats = categoryStatistics(column);
                processNewCategoryStatistics(report, stats);
                appendColumnReport(column, type, categoryProperties(*stats));
            } else if (type == characterColumn) {
                const StringStatisticsPtr stats = stringStatistics(column);
                processNewStringStatistics(report, stats);
                appendColumnReport(column, type, stringProperties(*stats));
            } else if (type == dateColumn) {
                const DateStatisticsPtr stats = dateStatistics(column);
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

// one visitor feeds every algorithm in a single pass over the column
NumericStatisticsPtr ReportGenerator::numericStatistics(size64 column) const {
    const NumericStatisticsPtr stats = std::make_shared<NumericStatistics>();
    initStatistics(*stats, column);

    const std::shared_ptr<ReduceAlgorithm> minAlgorithm = std::make_shared<MinAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> maxAlgorithm = std::make_shared<MaxAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> meanAlgorithm = std::make_shared<MeanAlgorithm>();
    const std::shared_ptr<ReduceAlgorithm> sumAlgorithm = std::make_shared<SumAlgorithm>();
    const std::shared_ptr<MedianAlgorithm> medianAlgorithm = std::make_shared<MedianAlgorithm>();
    medianAlgorithm->reserve(_dataframe->rowCount());  // upper bound - NA and unparsable cells are skipped

    const NumericRowVisitor visitor({minAlgorithm, maxAlgorithm, meanAlgorithm, sumAlgorithm, medianAlgorithm});
    visitor.visit(*_dataframe, static_cast<size32>(column));

    if (minAlgorithm->valid()) stats->min = minAlgorithm->result();
    if (maxAlgorithm->valid()) stats->max = maxAlgorithm->result();
    if (meanAlgorithm->valid()) stats->mean = meanAlgorithm->result();
    if (sumAlgorithm->valid()) stats->sum = sumAlgorithm->result();
    if (medianAlgorithm->valid()) stats->median = medianAlgorithm->result();
    return stats;
}

// no category visitor exists, so the column is scanned directly
CategoryStatisticsPtr ReportGenerator::categoryStatistics(size64 column) const {
    const CategoryStatisticsPtr stats = std::make_shared<CategoryStatistics>();
    initStatistics(*stats, column);
    stats->naCount = 0;

    CategoryAlgorithm algorithm(_dataframe->columnName(column));
    const size64 rows = _dataframe->rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = _dataframe->at(column, i);
        if (cell == NA_DEFAULT)  // TODO handle configurable NA
            stats->naCount += 1;
        else
            algorithm.process(cell);
    }
    algorithm.calculate();

    // look percentages up by label - rounding can tie two different counts, so the percentage
    // order is not guaranteed to match the count order
    std::unordered_map<std::string_view, double> percentages;
    for (const StringPercentage& p : algorithm.labelPercentages()) percentages[p.value] = p.count.value_or(0);

    for (const StringCount& c : algorithm.labelCounts()) {
        stats->labelCounts.push_back(c.count.value_or(0));
        stats->labels.emplace_back(c.value);
        stats->labelPercentages.push_back(percentages[c.value]);
    }
    stats->categories = static_cast<size16>(stats->labels.size());
    return stats;
}

StringStatisticsPtr ReportGenerator::stringStatistics(size64 column) const {
    const StringStatisticsPtr stats = std::make_shared<StringStatistics>();
    initStatistics(*stats, column);
    stats->naCount = 0;

    StringAlgorithm algorithm;
    const size64 rows = _dataframe->rowCount();
    algorithm.setRows(static_cast<size32>(rows));
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = _dataframe->at(column, i);
        algorithm.process(cell);
        if (cell == NA_DEFAULT) stats->naCount += 1;  // TODO handle configurable NA
    }
    algorithm.calculate();  // find top values

    stats->shortest = algorithm.shortest();
    stats->longest = algorithm.longest();
    stats->emptyCount = algorithm.emptyCount();
    stats->commonValues = algorithm.commonValues();
    return stats;
}

DateStatisticsPtr ReportGenerator::dateStatistics(size64 column) const {
    const DateStatisticsPtr stats = std::make_shared<DateStatistics>();
    initStatistics(*stats, column);
    stats->naCount = 0;

    DateAlgorithm algorithm;
    const size64 rows = _dataframe->rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = _dataframe->at(column, i);
        if (cell == NA_DEFAULT) {  // TODO handle configurable NA
            stats->naCount += 1;
            continue;
        }
        const QDateTime date = QDateTime::fromString(QString::fromUtf8(cell.data(), static_cast<qsizetype>(cell.size())), Qt::ISODate);  // TODO parser get date string format
        // invalid dates sort before every valid one, so would always become the oldest
        if (date.isValid()) algorithm.process(date);
    }
    algorithm.calculate();

    // oldest/newest stay invalid when the column has no valid dates
    if (algorithm.rows() > 0) {
        stats->oldestDate = algorithm.oldest();
        stats->newestDate = algorithm.newest();
    }
    return stats;
}

void ReportGenerator::initStatistics(ColumnStatistics& stats, size64 column) const {
    stats.dataframe = _dataframe->id();
    stats.column = static_cast<size32>(column);
    stats.columnName = _dataframe->columnName(column);
    stats.n = static_cast<size32>(_dataframe->rowCount());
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

void ReportGenerator::appendRealProperty(Properties& properties, const std::string& property, double value) {
    appendProperty(properties, property, std::to_string(value));
}

void ReportGenerator::appendProperty(Properties& properties, const std::string& property, const std::string& value) {
    properties.emplace_back(property, value);
}

std::string ReportGenerator::dateText(const QDateTime& date) {
    if (!date.isValid()) return "?";
    return date.toString(Qt::ISODate).toStdString();
}

}  // namespace dtp
