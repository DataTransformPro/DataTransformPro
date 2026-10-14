#include "ColumnStatisticsCalculator.h"

#include "core/DateParser.h"
#include "core/Preference.h"
#include "core/StrUtil.h"
#include "math/CategoryAlgorithm.h"
#include "math/DateAlgorithm.h"
#include "math/KernelDensityAlgorithm.h"
#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/Rand.h"
#include "math/StringAlgorithm.h"
#include "math/SumAlgorithm.h"

#include <QDateTime>
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>

namespace dtp {

namespace {

bool cancelled(const std::atomic<bool>* cancelRequested) {
    return cancelRequested != nullptr && cancelRequested->load(std::memory_order_relaxed);
}

template <typename StatsT>
std::shared_ptr<StatsT> makeStatistics(const DataFrame& df, size64 column) {
    const std::shared_ptr<StatsT> stats = std::make_shared<StatsT>();
    stats->dataframe = df.id();
    stats->column = static_cast<size32>(column);
    stats->columnName = df.columnName(column);
    stats->n = static_cast<size32>(df.rowCount());
    stats->naCount = 0;
    return stats;
}

// nullopt if the cell is not a valid number for the column type
std::optional<double> parseNumericCell(ColumnType cellType, std::string_view cell) {
    switch (cellType) {
        case integerColumn: {
            // 64-bit so values beyond 2^31 aren't silently dropped as unparsable
            const std::optional<std::int64_t> val = strutil::parseNumber<std::int64_t>(cell);
            if (val.has_value()) return static_cast<double>(*val);
            return std::nullopt;
        }
        case realColumn:
            return strutil::parseNumber<double>(cell);
        default:
            return std::nullopt;
    }
}

// empty if the dataframe has no date format preference
QString preferredDateFormat(const DataFrame& df) {
    const UserPreferenceListPtr& prefs = df.preferences();
    if (prefs == nullptr) return {};
    const UserPreferencePtr pref = prefs->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT);
    if (pref == nullptr) return {};
    return QString::fromStdString(pref->value());
}

// Parses with the user's preferred format, then the column's detected format, falling back to ISO.
// Until a format is detected, the DateParser guesses candidates from the cell and the first one that
// parses becomes the column format. Invalid QDateTime if the cell is not a date.
QDateTime parseDateCell(const QString& qstr, std::string_view cell, const QString& preferredFormat, DateParser& dateParser, QString& dateFormat) {
    if (!preferredFormat.isEmpty()) {
        const QDateTime dt = QDateTime::fromString(qstr, preferredFormat);
        if (dt.isValid()) return dt;
    }
    if (!dateFormat.isEmpty()) {
        const QDateTime dt = QDateTime::fromString(qstr, dateFormat);
        if (dt.isValid()) return dt;
    }
    const QDateTime iso = QDateTime::fromString(qstr, Qt::ISODate);
    if (iso.isValid() || !dateFormat.isEmpty()) return iso;

    if (!dateParser.parse(cell)) return {};
    for (const std::string& fmt : dateParser.dateFormats()) {
        const QString candidate = QString::fromStdString(fmt);
        const QDateTime dt = QDateTime::fromString(qstr, candidate);
        if (dt.isValid()) {
            dateFormat = candidate;
            return dt;
        }
    }
    return {};
}

}  // namespace

NumericStatisticsPtr calculateNumericStatistics(const DataFrame& df, size64 column, ColumnType type, const std::atomic<bool>* cancelRequested) {
    const NumericStatisticsPtr stats = makeStatistics<NumericStatistics>(df, column);

    MeanAlgorithm meanAlgorithm;
    MinAlgorithm minAlgorithm;
    MaxAlgorithm maxAlgorithm;
    MedianAlgorithm medianAlgorithm;
    SumAlgorithm sumAlgorithm;
    KernelDensityAlgorithm kdeAlgorithm;

    const size32 sampleSize = 256;  // 256 data points for prob density function calculation
    const size64 rows = df.rowCount();
    medianAlgorithm.reserve(rows);  // upper bound - NA and unparsable cells are skipped

    // small dataframes feed every row to the KDE; large ones only a random sample of about sampleSize rows
    const double probRowSampled = rows < sampleSize ? 1.0 : sampleSize / static_cast<double>(rows);
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = df.at(column, i);

        // parse once and feed the value to every algorithm
        if (const std::optional<double> val = parseNumericCell(type, cell)) {
            meanAlgorithm.process(*val);
            minAlgorithm.process(*val);
            maxAlgorithm.process(*val);
            medianAlgorithm.process(*val);
            sumAlgorithm.process(*val);
            if (rows < sampleSize || randomProbability() < probRowSampled) kdeAlgorithm.process(*val);
        }
        if (cancelled(cancelRequested)) return nullptr;
        if (cell == NA_DEFAULT) stats->naCount += 1;  // TODO handle configurable NA
    }
    // columns over MedianAlgorithm::BUFFER_LIMIT values need extra passes for an exact median
    // without holding the whole column in memory
    while (medianAlgorithm.nextPass()) {
        for (size64 i = 0; i < rows; i++) {
            if (const std::optional<double> val = parseNumericCell(type, df.at(column, i))) medianAlgorithm.process(*val);
            if (cancelled(cancelRequested)) return nullptr;
        }
    }
    meanAlgorithm.calculate();
    minAlgorithm.calculate();
    maxAlgorithm.calculate();
    medianAlgorithm.calculate();
    sumAlgorithm.calculate();
    kdeAlgorithm.calculate();

    if (sumAlgorithm.valid()) stats->sum = sumAlgorithm.result();
    if (minAlgorithm.valid()) stats->min = minAlgorithm.result();
    if (maxAlgorithm.valid()) stats->max = maxAlgorithm.result();
    if (meanAlgorithm.valid()) stats->mean = meanAlgorithm.result();
    if (medianAlgorithm.valid()) stats->median = medianAlgorithm.result();
    if (kdeAlgorithm.valid()) stats->kde = kdeAlgorithm.result();
    return stats;
}

StringStatisticsPtr calculateStringStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested) {
    const StringStatisticsPtr stats = makeStatistics<StringStatistics>(df, column);

    const size64 rows = df.rowCount();
    StringAlgorithm stringAlgorithm;
    stringAlgorithm.setRows(rows);

    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = df.at(column, i);
        stringAlgorithm.process(cell);
        if (cancelled(cancelRequested)) return nullptr;
        if (cell == NA_DEFAULT) stats->naCount += 1;  // TODO handle configurable NA
    }

    stringAlgorithm.calculate();  // find top values

    stats->shortest = stringAlgorithm.shortest();
    stats->longest = stringAlgorithm.longest();
    stats->emptyCount = stringAlgorithm.emptyCount();
    stats->commonValues.assign(stringAlgorithm.commonValues().begin(), stringAlgorithm.commonValues().end());
    return stats;
}

DateStatisticsPtr calculateDateStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested) {
    const DateStatisticsPtr stats = makeStatistics<DateStatistics>(df, column);

    DateAlgorithm dateAlgorithm;
    DateParser dateParser;
    const QString preferredFormat = preferredDateFormat(df);
    QString dateFormat;  // detected from the first cell that parses, reused for the rest of the column

    const size64 rows = df.rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = df.at(column, i);

        if (cell == NA_DEFAULT) {  // TODO handle configurable NA
            stats->naCount += 1;
        } else {
            const QString qstr = QString::fromUtf8(cell.data(), static_cast<qsizetype>(cell.size()));
            dateAlgorithm.process(parseDateCell(qstr, cell, preferredFormat, dateParser, dateFormat));
        }
        if (cancelled(cancelRequested)) return nullptr;
    }

    dateAlgorithm.calculate();  // find top values

    // oldest/newest stay invalid when the column has no valid dates
    if (dateAlgorithm.valid()) {
        stats->oldestDate = dateAlgorithm.oldest();
        stats->newestDate = dateAlgorithm.newest();
    }
    return stats;
}

CategoryStatisticsPtr calculateCategoryStatistics(const DataFrame& df, size64 column, const std::atomic<bool>* cancelRequested) {
    const CategoryStatisticsPtr stats = makeStatistics<CategoryStatistics>(df, column);

    // calculate categories as we go
    CategoryAlgorithm algo(df.columnName(column));

    const size64 rows = df.rowCount();
    for (size64 i = 0; i < rows; i++) {
        const std::string_view cell = df.at(column, i);
        if (cell != NA_DEFAULT)  // TODO handle configurable NA
            algo.process(cell);
        else
            stats->naCount += 1;

        if (cancelled(cancelRequested)) return nullptr;
    }

    algo.calculate();  // find top values

    // NA cells are counted separately and empty cells are skipped by the algorithm
    assert(algo.rows() + stats->naCount <= rows);
    for (const LabelStatistic& s : algo.labelStatistics()) {
        stats->labels.emplace_back(s.label);
        stats->labelCounts.push_back(s.count);
        stats->labelPercentages.push_back(s.percent);
    }
    stats->categories = static_cast<size16>(stats->labels.size());
    return stats;
}

}  // namespace dtp
