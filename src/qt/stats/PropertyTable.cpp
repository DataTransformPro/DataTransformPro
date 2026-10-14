#include "PropertyTable.h"

#include <QLocale>
#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"
#include "math/Math.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("PropertyTable", LOG_FILE());

// stats->n is 0 for an empty (eg. header-only) column - naCount/n would otherwise be a floating
// point division by zero, silently displaying "nan%" in the property table instead of a sensible value
static double naPercentage(size32 naCount, size32 n) {
    if (n == 0) return 0.0;
    return roundTo((static_cast<double>(naCount) / n) * 100.0);
}

static QTableWidgetItem* centeredItem(const QString& text) {
    // ownership passes to the table in setItem()
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

static void addRow(QTableWidget* table, const QString& name, const QString& value) {
    const int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, 0, centeredItem(name));
    table->setItem(row, 1, centeredItem(value));
}

static void addRow(QTableWidget* table, const std::string& name, const std::string& value) {
    addRow(table, QString::fromStdString(name), QString::fromStdString(value));
}

static void addIntegerRow(QTableWidget* table, const std::string& name, size32 value) {
    addRow(table, QString::fromStdString(name), QLocale().toString(value));
}

static void addDoubleRow(QTableWidget* table, const std::string& name, double value) {
    addRow(table, QString::fromStdString(name), QLocale().toString(value));
}

static void addHeaderRow(QTableWidget* table, const std::string& name, const std::string& value) {
    QFont font(table->font());
    font.setBold(true);

    const int row = table->rowCount();
    table->insertRow(row);
    QTableWidgetItem* nameItem = centeredItem(QString::fromStdString(name));
    nameItem->setFont(font);
    table->setItem(row, 0, nameItem);

    QTableWidgetItem* valueItem = centeredItem(QString::fromStdString(value));
    valueItem->setFont(font);
    table->setItem(row, 1, valueItem);
}

// empties the table and writes the "Column"/"Rows" rows shared by every statistics type
static void beginTable(QTableWidget* table, const ColumnStatistics& stats) {
    table->clear();
    table->setRowCount(0);
    setPropertyTableColumnNames(table);

    addRow(table, std::string("Column"), stats.columnName + " [" + std::to_string(stats.column) + "]");
    addIntegerRow(table, std::string("Rows"), stats.n);
}

static void addMissingValueRows(QTableWidget* table, size32 naCount, size32 n) {
    addIntegerRow(table, std::string("Missing (NA)"), naCount);
    addDoubleRow(table, std::string("Missing (NA) %"), naPercentage(naCount, n));
}

void setPropertyTableColumnNames(QTableWidget* table) {
    QStringList headers;
    headers << "Column Property" << "Value";
    table->setHorizontalHeaderLabels(headers);
}

void showPropertyTable(QTableWidget* table, const NumericStatisticsPtr& stats) {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    beginTable(table, *stats);

    addDoubleRow(table, std::string("Minimum"), stats->min);
    addDoubleRow(table, std::string("Maximum"), stats->max);
    addDoubleRow(table, std::string("Mean"), stats->mean);
    addDoubleRow(table, std::string("Median"), stats->median);
    addDoubleRow(table, std::string("Sum"), stats->sum);
    addMissingValueRows(table, stats->naCount, stats->n);
}

void showPropertyTable(QTableWidget* table, const StringStatisticsPtr& stats) {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    beginTable(table, *stats);

    addIntegerRow(table, std::string("Shortest Length"), stats->shortest);
    addIntegerRow(table, std::string("Longest Length"), stats->longest);
    addIntegerRow(table, std::string("Empty Values"), stats->emptyCount);
    addMissingValueRows(table, stats->naCount, stats->n);

    addHeaderRow(table, std::string("Common Values"), std::string("Count"));
    for (const CountedItem<std::string>& top : stats->commonValues) {
        addIntegerRow(table, top.value, top.count.value());
    }
}

void showPropertyTable(QTableWidget* table, const DateStatisticsPtr& stats) {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    beginTable(table, *stats);

    addRow(table, QString("Oldest Date"), QLocale().toString(stats->oldestDate));
    addRow(table, QString("Newest Date"), QLocale().toString(stats->newestDate));
    addMissingValueRows(table, stats->naCount, stats->n);
}

void showPropertyTable(QTableWidget* table, const CategoryStatisticsPtr& stats) {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    beginTable(table, *stats);

    const std::vector<std::string>& labels = stats->labels;
    addIntegerRow(table, std::string("Categories"), labels.size());

    // show counts for all categories
    const std::vector<size32>& counts = stats->labelCounts;
    const std::vector<double>& percent = stats->labelPercentages;

    if (labels.size() != counts.size() || labels.size() != percent.size()) {
        logger->error("CategoryStatistics::labelCounts and labelPercentages are not the same size");
        return;
    }
    for (size_t i = 0; i < labels.size(); ++i) {
        const QString display = QString::number(counts[i]) + " (" + QString::number(percent[i]) + "%)";
        addRow(table, QString::fromStdString("label: " + labels[i]), display);
    }
    addMissingValueRows(table, stats->naCount, stats->n);
}

}  // namespace dtp
