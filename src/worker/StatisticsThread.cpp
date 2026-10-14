#include "StatisticsThread.h"

#include "core/Preference.h"
#include "core/StrUtil.h"
#include "io/Directory.h"
#include "math/CategoryAlgorithm.h"
#include "math/DateAlgorithm.h"
#include "math/KernelDensityEstimator.h"
#include "math/MaxAlgorithm.h"
#include "math/MeanAlgorithm.h"
#include "math/MedianAlgorithm.h"
#include "math/MinAlgorithm.h"
#include "math/StringAlgorithm.h"
#include "math/SumAlgorithm.h"
#include "math/Hash.h"
#include "math/KernelDensityAlgorithm.h"
#include "math/Rand.h"
#include "system/CrashHelper.h"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <spdlog/sinks/basic_file_sink.h>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("StatisticsThread", LOG_FILE());

// constructor executes in the old thread
StatisticsThread::StatisticsThread(const DataFramePtr& df, size64 column) : _dataframe(df), _column(column) {
    _id = id(_dataframe, _column);
    logger->info("StatisticsThread {} - start: {} - {}", _id, _dataframe->name(), _column);
}

StatisticsThread::~StatisticsThread() {
    if (isRunning()) {
        kill();
        logger->debug("StatisticsThread {} still running - cancel requested, waiting for cooperative shutdown", _id);
        if (!wait(5000)) {
            logger->error("StatisticsThread {} did not stop within 5s of cancel request; continuing to wait rather than terminate()", _id);
            wait();
        }
        logger->info("StatisticsThread {} - destroy OK after wait", _id);
    } else
        logger->info("StatisticsThread {} - destroy OK", _id);
}

size32 StatisticsThread::id() const {
    return _id;
}

void StatisticsThread::kill() {
    _terminateRequested.store(true, std::memory_order_relaxed);
}

size32 StatisticsThread::id(const DataFramePtr& df, size64 column) {
    return generateHash(df->id().c_str()) ^ (column * 9127011);
}

/**
 *  does not need to be performant, just no collisions, ever
 * @param dataframeId
 * @param column
 * @return
 */
Id StatisticsThread::id(const Id& dataframeId, size64 column) {
    return dataframeId + "-" + std::to_string(column);
}

// This could start before metadata is fully loaded (very unlikely as
// metadata is very small), so we wait for it to be ready. The wait wakes as soon as
// DataFrameMetadata::markReady() is called; the timeout only bounds how long kill() can go
// unnoticed, since this thread has no event loop to deliver a cancel signal.
void StatisticsThread::run() {
    if (!installThreadAltStack()) logger->warn("StatisticsThread {} - alternate signal stack not installed, a stack overflow will not be reported", _id);
    constexpr std::chrono::milliseconds CANCEL_CHECK_INTERVAL{100};
    DataFrameMetadataPtr meta = _dataframe->metadata();

    bool loggedWait = false;
    while (meta == nullptr || !meta->isReady()) {
        if (_terminateRequested.load(std::memory_order_relaxed)) return;
        if (!loggedWait) {
            logger->debug("StatisticsThread {} waiting for metadata to load...", _id);
            loggedWait = true;
        }
        // the loader attaches metadata before its thread starts, so null is not expected here
        if (meta == nullptr)
            msleep(CANCEL_CHECK_INTERVAL.count());
        else
            meta->waitUntilReady(CANCEL_CHECK_INTERVAL);
        meta = _dataframe->metadata();  // re-fetch in case a reload attached a new object
    }
    const ColumnType type = meta->columnType(_column);
    logger->info("column type {}", std::to_string(type));
    if (type == integerColumn || type == realColumn)
        runNumeric();
    else if (type == characterColumn)
        runString();
    else if (type == categoryColumn)
        runCategory(meta);
    else if (type == dateColumn)
        runDate();
    else if (type == unknownColumn) {
        logger->error("StatisticsThread {} will do nothing for unknown column {} in dataframe {}", _id, _column, _dataframe->name());
    } else {
        // boolean and mixed columns have no statistics yet
        logger->debug("StatisticsThread {} has no statistics for the type of column {} in dataframe {}", _id, _column, _dataframe->name());
    }
}

// Creates and initialises the statistics object for this column, runs compute(stats) and, if it
// returns true, emits complete(). compute returns false when it was cancelled or could not produce
// statistics. Exceptions are logged here so a failing column never takes the thread down.
template <typename StatsT, typename Compute>
void StatisticsThread::runWithStats(const char* kind, Compute&& compute) {
    try {
        const std::shared_ptr<StatsT> stats = std::make_shared<StatsT>();
        stats->dataframe = _dataframe->id();
        stats->column = _column;
        stats->columnName = _dataframe->columnName(_column);
        stats->naCount = 0;

        if (!compute(stats)) return;

        emit complete(stats);
        logger->info("StatisticsThread {} completed for {} column {} - {}", _id, kind, _dataframe->name(), _column);
    } catch (const std::exception& e) {
        logger->error("Failed to process {} dataframe {} column: {} - {}", kind, _dataframe->name(), _column, e.what());
    } catch (...) {
        logger->error("Unexpected error. Failed to process {} dataframe {} column: {}", kind, _dataframe->name(), _column);
    }
}

void StatisticsThread::runNumeric() {
    logger->info("runNumeric started");
    runWithStats<NumericStatistics>("numeric", [this](const NumericStatisticsPtr& stats) {
        MeanAlgorithm meanAlgorithm;
        MinAlgorithm minAlgorithm;
        MaxAlgorithm maxAlgorithm;
        MedianAlgorithm medianAlgorithm;
        SumAlgorithm sumAlgorithm;
        KernelDensityAlgorithm kdeAlgorithm;

        const size32 sampleSize = 256;  // 256 data points for prob density function calculation
        const size64 rows = _dataframe->rowCount();
        const ColumnType cellType = _dataframe->metadata()->columnType(_column);
        medianAlgorithm.reserve(rows);  // upper bound - NA and unparsable cells are skipped

        // small dataframes feed every row to the KDE; large ones only a random sample of about sampleSize rows
        const double probRowSampled = rows < sampleSize ? 1.0 : sampleSize / static_cast<double>(rows);
        for (size64 i = 0; i < rows; i++) {
            const std::string_view cell = _dataframe->at(_column, i);

            // parse once and feed the value to every algorithm. cellType is always integerColumn or
            // realColumn here - run() only dispatches to runNumeric() for those two types
            if (const std::optional<double> val = parseNumericCell(cellType, cell)) {
                meanAlgorithm.process(*val);
                minAlgorithm.process(*val);
                maxAlgorithm.process(*val);
                medianAlgorithm.process(*val);
                sumAlgorithm.process(*val);
                if (rows < sampleSize || randomProbability() < probRowSampled) kdeAlgorithm.process(*val);
            }
            if (_terminateRequested.load(std::memory_order_relaxed)) return false;
            if (cell == NA_DEFAULT) stats->naCount += 1;  // TODO handle configurable NA
        }
        // columns over MedianAlgorithm::BUFFER_LIMIT values need extra passes for an exact median
        // without holding the whole column in memory
        while (medianAlgorithm.nextPass()) {
            for (size64 i = 0; i < rows; i++) {
                if (const std::optional<double> val = parseNumericCell(cellType, _dataframe->at(_column, i)))
                    medianAlgorithm.process(*val);
                if (_terminateRequested.load(std::memory_order_relaxed)) return false;
            }
        }
        meanAlgorithm.calculate();
        minAlgorithm.calculate();
        maxAlgorithm.calculate();
        medianAlgorithm.calculate();
        sumAlgorithm.calculate();
        kdeAlgorithm.calculate();

        stats->n = rows;
        if (sumAlgorithm.valid()) stats->sum = sumAlgorithm.result();
        if (minAlgorithm.valid()) stats->min = minAlgorithm.result();
        if (maxAlgorithm.valid()) stats->max = maxAlgorithm.result();
        if (meanAlgorithm.valid()) stats->mean = meanAlgorithm.result();
        if (medianAlgorithm.valid()) stats->median = medianAlgorithm.result();
        if (kdeAlgorithm.valid()) stats->kde = kdeAlgorithm.result();
        return true;
    });
}

void StatisticsThread::runString() {
    runWithStats<StringStatistics>("string", [this](const StringStatisticsPtr& stats) {
        const size64 rows = _dataframe->rowCount();
        StringAlgorithm stringAlgorithm;
        stringAlgorithm.setRows(rows);

        for (size64 i = 0; i < rows; i++) {
            // every row of small dataframe
            const std::string_view cell = _dataframe->at(_column, i);
            stringAlgorithm.process(cell);
            if (_terminateRequested.load(std::memory_order_relaxed)) return false;
            if (cell == NA_DEFAULT) stats->naCount += 1;  // TODO handle configurable NA
        }

        stringAlgorithm.calculate();  // find top values

        stats->n = rows;
        stats->shortest = stringAlgorithm.shortest();
        stats->longest = stringAlgorithm.longest();
        stats->emptyCount = stringAlgorithm.emptyCount();
        stats->commonValues.assign(stringAlgorithm.commonValues().begin(), stringAlgorithm.commonValues().end());
        return true;
    });
}

void StatisticsThread::runDate() {
    runWithStats<DateStatistics>("date", [this](const DateStatisticsPtr& stats) {
        DateAlgorithm dateAlgorithm;
        DateParser dateParser;
        const QString preferredFormat = preferredDateFormat();
        QString dateFormat;  // detected from the first cell that parses, reused for the rest of the column

        const size64 rows = _dataframe->rowCount();

        for (size64 i = 0; i < rows; i++) {
            // every row of small dataframe
            const std::string_view cell = _dataframe->at(_column, i);

            if (cell == NA_DEFAULT) {  // TODO handle configurable NA
                stats->naCount += 1;
            } else {
                const QString qstr = QString::fromUtf8(cell.data(), static_cast<qsizetype>(cell.size()));
                dateAlgorithm.process(parseDateCell(qstr, cell, preferredFormat, dateParser, dateFormat));
            }
            if (_terminateRequested.load(std::memory_order_relaxed)) return false;
        }

        dateAlgorithm.calculate();  // find top values

        stats->n = rows;
        // oldest/newest stay invalid when the column has no valid dates
        if (dateAlgorithm.valid()) {
            stats->oldestDate = dateAlgorithm.oldest();
            stats->newestDate = dateAlgorithm.newest();
        }
        return true;
    });
}

void StatisticsThread::runCategory(const DataFrameMetadataPtr& meta) {
    runWithStats<CategoryStatistics>("category", [this, &meta](const CategoryStatisticsPtr& stats) {
        // const std::optional<const CategoryPtr> category = meta->columnCategory(_column);
        // if (!category.has_value()) {
        //     logger->error("StatisticsThread failed to start for {} dataframe category column: {} - column not a category.", _dataframe->name(), _column);
        //     return false;
        // }

        // calculate categories as we go
        CategoryAlgorithm algo(_dataframe->columnName(_column));

        const size64 rows = _dataframe->rowCount();

        for (size64 i = 0; i < rows; i++) {
            // every row of small dataframe
            const std::string_view cell = _dataframe->at(_column, i);
            if (cell != NA_DEFAULT) {
                algo.process(cell);
            }
            else {
                stats->naCount += 1;
            }

            if (_terminateRequested.load(std::memory_order_relaxed)) return false;
        }

        algo.calculate();  // find top values

        // NA cells are counted separately and empty cells are skipped by the algorithm
        assert(algo.rows() + stats->naCount <= rows);
        stats->n = rows;
        for (const LabelStatistic& s : algo.labelStatistics()) {
            stats->labels.emplace_back(s.label);
            stats->labelCounts.push_back(s.count);
            stats->labelPercentages.push_back(s.percent);
        }
        return true;
    });
}

// empty if the dataframe has no date format preference
QString StatisticsThread::preferredDateFormat() const {
    const UserPreferenceListPtr& prefs = _dataframe->preferences();
    if (prefs == nullptr) return {};
    const UserPreferencePtr pref = prefs->preference(PREF_CAT_DATA_PROCESS, PREF_FIELD_DATE_FORMAT);
    if (pref == nullptr) return {};
    return QString::fromStdString(pref->value());
}

// Parses with the user's preferred format, then the column's detected format, falling back to ISO.
// Until a format is detected, the DateParser guesses candidates from the cell and the first one that
// parses becomes the column format.
QDateTime StatisticsThread::parseDateCell(const QString& qstr, std::string_view cell, const QString& preferredFormat, DateParser& dateParser,
                                          QString& dateFormat) {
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

std::optional<double> StatisticsThread::parseNumericCell(ColumnType cellType, std::string_view cell) {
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

}  // namespace dtp
