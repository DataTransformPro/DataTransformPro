#ifndef DTP_REPORTGENERATOR_H
#define DTP_REPORTGENERATOR_H

#include <string>
#include <utility>
#include <vector>

#include "model/SingleReport.h"
#include "model/dataframe/ColumnStatistics.h"
#include "model/dataframe/DataFrame.h"
#include "dtp/model/FileReport.h"

namespace dtp {

class ReportGenerator : public QObject {
    Q_OBJECT
    // ordered (name, value) pairs for one column - shared by the report text and the plugin report
    using Properties = std::vector<std::pair<std::string, std::string>>;

    Id _id = generateId("rg");
    DataFramePtr _dataframe;
    api::FileReport _fileReport;

   public:
    explicit ReportGenerator(const DataFramePtr& dataframe);

    ~ReportGenerator() override = default;

    SingleReportPtr run();

    // the same statistics as run()'s report, structured for a report plugin. Filled by run()
    const api::FileReport& fileReport() const;

    const Id& id() const;

    ReportGenerator(const ReportGenerator&) = delete;

    ReportGenerator(ReportGenerator&&) = delete;

    ReportGenerator& operator=(const ReportGenerator&) = delete;

    ReportGenerator& operator=(ReportGenerator&&) = delete;

    // not slots: static, and never connected to a signal
    static void processNewStringStatistics(const SingleReportPtr& report, const StringStatisticsPtr& stats);

    static void processNewDateStatistics(const SingleReportPtr& report, const DateStatisticsPtr& stats);

   public slots:
    void processNewNumericStatistics(const SingleReportPtr& report, const NumericStatisticsPtr& stats);

    void processNewCategoryStatistics(const SingleReportPtr& report, const CategoryStatisticsPtr& stats);

   private:
    NumericStatisticsPtr numericStatistics(size64 column) const;

    CategoryStatisticsPtr categoryStatistics(size64 column) const;

    StringStatisticsPtr stringStatistics(size64 column) const;

    DateStatisticsPtr dateStatistics(size64 column) const;

    void initStatistics(ColumnStatistics& stats, size64 column) const;

    void appendColumnReport(size64 column, ColumnType type, const Properties& properties);

    static Properties numericProperties(const NumericStatistics& stats);

    static Properties stringProperties(const StringStatistics& stats);

    static Properties categoryProperties(const CategoryStatistics& stats);

    static Properties dateProperties(const DateStatistics& stats);

    // "<columnName> => <tag> name: value, ..."
    static void appendLine(const SingleReportPtr& report, const std::string& prefix, const Properties& properties);

    static void appendRealProperty(Properties& properties, const std::string& property, double value);

    static void appendProperty(Properties& properties, const std::string& property, const std::string& value);

    // ISO 8601, or "?" for an invalid date
    static std::string dateText(const QDateTime& date);
};

using ReportGeneratorPtr = std::shared_ptr<ReportGenerator>;

}  // namespace dtp

#endif
