#include "SampleFileReport.h"

namespace dtp {

namespace {

api::ColumnReport numericColumn(const QString& name, unsigned position, const QString& type, const QString& min, const QString& max,
                                const QString& mean, const QString& median) {
    api::ColumnReport column{name, position, type, {}};
    column.data.insert(QStringLiteral("min"), min);
    column.data.insert(QStringLiteral("max"), max);
    column.data.insert(QStringLiteral("mean"), mean);
    column.data.insert(QStringLiteral("median"), median);
    return column;
}

api::ColumnReport categoryColumn(const QString& name, unsigned position, const QString& type, const QString& categories,
                                 const QString& mostCommon) {
    api::ColumnReport column{name, position, type, {}};
    column.data.insert(QStringLiteral("categories"), categories);
    column.data.insert(QStringLiteral("most common"), mostCommon);
    return column;
}

}  // namespace

api::FileReport sampleFileReport() {
    api::FileReport report;
    report.path = QStringLiteral("gene_cancer_sig_neg.csv");
    report.rows = 63;

    report.data = {
        categoryColumn("gene", 0, "String", "48", "ATM (4)"),
        categoryColumn("cancer", 1, "Category", "18", "UCEC (17)"),
        categoryColumn("gene_type", 2, "Category", "5", "tsg (24)"),
        numericColumn("CNV", 3, "Real", "-1.007", "-0.01587", "-0.4285", "-0.3846"),
        numericColumn("purity", 4, "Real", "0.4325", "0.9119", "0.6430", "0.6425"),
        numericColumn("ploidy", 5, "Real", "1.943", "3.188", "2.295", "2.217"),
        numericColumn("t_alt_count", 6, "Real", "9.563", "68.83", "30.63", "27.53"),
        numericColumn("t_ref_count", 7, "Real", "25.19", "193.8", "63.28", "56.48"),
        numericColumn("t_depth", 8, "Real", "35.13", "249.4", "94.17", "82.36"),
        numericColumn("dna_vaf", 9, "Real", "0.1905", "0.5741", "0.3552", "0.3352"),
        numericColumn("p_value_raw", 10, "Real", "2.710e-17", "0.04356", "0.01028", "0.007424"),
        numericColumn("slope", 11, "Real", "-1.362", "0.9745", "-0.03397", "-0.04069"),
        numericColumn("p_cnv", 12, "Real", "0.001021", "0.8662", "0.2751", "0.1526"),
        numericColumn("mutation_count", 13, "Integer", "1", "156", "16.98", "7"),
        numericColumn("p_value", 14, "Real", "3.524e-15", "0.08988", "0.02819", "0.03016"),
        categoryColumn("cnv_type", 15, "Category", "1", "Deletion (63)"),
    };
    report.columns = static_cast<unsigned>(report.data.size());
    return report;
}

}  // namespace dtp
