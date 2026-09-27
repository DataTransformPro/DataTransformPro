#ifndef DTP_REPORTGENERATOR_H
#define DTP_REPORTGENERATOR_H

#include "model/SingleReport.h"
#include "model/dataframe/ColumnStatistics.h"
#include "model/dataframe/DataFrame.h"

namespace dtp {

class ReportGenerator : public QObject {
    Q_OBJECT
    Id _id = generateId("rg");
    DataFramePtr _dataframe;

   public:
    explicit ReportGenerator(const DataFramePtr& dataframe);

    ~ReportGenerator() override = default;

    SingleReportPtr run();

    const Id& id() const;

    ReportGenerator(const ReportGenerator&) = delete;

    ReportGenerator(ReportGenerator&&) = delete;

    ReportGenerator& operator=(const ReportGenerator&) = delete;

    ReportGenerator& operator=(ReportGenerator&&) = delete;

   public:
    // not slots: static, and never connected to a signal
    static void processNewStringStatistics(const SingleReportPtr& report, const StringStatisticsPtr& stats);

    static void processNewDateStatistics(const SingleReportPtr& report, const DateStatisticsPtr& stats);

   public slots:
    void processNewNumericStatistics(const SingleReportPtr& report, const NumericStatisticsPtr& stats);

    void processNewCategoryStatistics(const SingleReportPtr& report, const CategoryStatisticsPtr& stats);

   private:
    static void appendRealProperty(std::string& report, const std::string& property, double value);
};

using ReportGeneratorPtr = std::shared_ptr<ReportGenerator>;

}  // namespace dtp

#endif
