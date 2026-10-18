#include "StatisticsThread.h"

#include "ColumnStatisticsCalculator.h"
#include "io/Directory.h"
#include "math/Hash.h"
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
        runNumeric(type);
    else if (type == characterColumn)
        runString();
    else if (type == categoryColumn)
        runCategory();
    else if (type == dateColumn)
        runDate();
    else if (type == unknownColumn) {
        logger->error("StatisticsThread {} will do nothing for unknown column {} in dataframe {}", _id, _column, _dataframe->name());
    } else {
        // boolean and mixed columns have no statistics yet
        logger->debug("StatisticsThread {} has no statistics for the type of column {} in dataframe {}", _id, _column, _dataframe->name());
    }
}

// Runs calculate() and emits signal with its statistics, unless it was cancelled (nullptr).
// Exceptions are logged here so a failing column never takes the thread down.
template <typename Signal, typename Calculate>
void StatisticsThread::runWithStats(const char* kind, Signal signal, Calculate&& calculate) {
    try {
        const auto stats = calculate();
        if (stats == nullptr) return;

        emit(this->*signal)(stats);
        logger->info("StatisticsThread {} completed for {} column {} - {}", _id, kind, _dataframe->name(), _column);
    } catch (const std::exception& e) {
        logger->error("Failed to process {} dataframe {} column: {} - {}", kind, _dataframe->name(), _column, e.what());
    } catch (...) {
        logger->error("Unexpected error. Failed to process {} dataframe {} column: {}", kind, _dataframe->name(), _column);
    }
}

// run() only dispatches here for integerColumn or realColumn
void StatisticsThread::runNumeric(ColumnType type) {
    logger->info("runNumeric started");
    runWithStats("numeric", &StatisticsThread::numericComplete,
                 [this, type] { return calculateNumericStatistics(*_dataframe, _column, type, &_terminateRequested); });
}

void StatisticsThread::runString() {
    runWithStats("string", &StatisticsThread::stringComplete, [this] { return calculateStringStatistics(*_dataframe, _column, &_terminateRequested); });
}

void StatisticsThread::runDate() {
    runWithStats("date", &StatisticsThread::dateComplete, [this] { return calculateDateStatistics(*_dataframe, _column, &_terminateRequested); });
}

void StatisticsThread::runCategory() {
    runWithStats("category", &StatisticsThread::categoryComplete, [this] { return calculateCategoryStatistics(*_dataframe, _column, &_terminateRequested); });
}

}  // namespace dtp
