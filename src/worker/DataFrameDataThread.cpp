#include "DataFrameDataThread.h"

#include <fstream>
#include <spdlog/sinks/basic_file_sink.h>
#include "model/dataframe/DataFrameLoader.h"
#include "io/Directory.h"
#include "system/CrashHelper.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrameDataThread", LOG_FILE());

DataFrameDataThread::DataFrameDataThread(const std::filesystem::path& path, const InputConversionPtr& conversion) : _path(path), _conversion(conversion) {
    _id = generateSimpleId(path.string());
}

DataFrameDataThread::~DataFrameDataThread() {
    shutdown();
}

void DataFrameDataThread::shutdown() {
    // QThread::terminate() is deliberately not used: it can stop run() at an arbitrary point
    // inside DataFrame::load() -> MemoryMap::loadFile()/buildIndexes(), with no guarantee the
    // temp file/mapping is released cleanly. Request cooperative cancellation instead and wait
    // for run() to notice and return; escalate to an unbounded wait only if that takes unusually
    // long, rather than ever forcing the thread down.
    if (!this->isRunning()) {
        logger->info("DataFrameDataThread {} - shutdown OK", _id);
        return;
    }
    requestCancel();
    logger->debug("DataFrameDataThread {} still running - cancel requested, waiting for cooperative shutdown", _id);
    if (!this->wait(5000)) {
        logger->error("DataFrameDataThread {} did not stop within 5s of cancel request; continuing to wait rather than terminate()", _id);
        this->wait();
    }
    logger->info("DataFrameDataThread {} - shutdown OK after wait", _id);
}

void DataFrameDataThread::setDataFrame(const DataFramePtr& df) {
    _dataframe = df;
}

void DataFrameDataThread::requestCancel() {
    _cancelRequested.store(true, std::memory_order_relaxed);
}

bool DataFrameDataThread::failed() const {
    return _failed.load(std::memory_order_relaxed);
}

size32 DataFrameDataThread::rows() const {
    return _dataframe->rowCount();
}

size32 DataFrameDataThread::columns() const {
    return _dataframe->columnCount();
}

void DataFrameDataThread::run() {
    if (!installThreadAltStack()) logger->warn("DataFrameDataThread {} - alternate signal stack not installed, a stack overflow will not be reported", _id);
    if (_dataframe == nullptr) {
        logger->error("DataFrameDataThread {} failed to run as dataframe not set before starting. {}", _id, _path.string());
        return;
    }

    try {
        logger->info("DataFrameDataThread {} started - {}", _id, _path.string());
        _dataframe->load(&_cancelRequested);

        if (_cancelRequested.load(std::memory_order_relaxed)) {
            logger->info("DataFrameDataThread {} cancelled during load - not emitting complete()", _id);
            return;
        }

        if (_conversion != nullptr) _dataframe->metadata()->addMetadataConverters(_conversion);

        // signal metadata content readiness (not just pointer non-nullness) to other threads
        // - see DataFrameMetadata.h's class comment. Must happen after all metadata writes
        // above and before complete() is emitted.
        _dataframe->metadata()->markReady();

        logger->debug("DataFrameDataThread completed {}", _id);
        emit complete(_dataframe);
    } catch (std::exception& e) {
        _failed.store(true, std::memory_order_relaxed);
        logger->error("Failed to process data file: {}. Error was: {}", _path.string(), e.what());
    } catch (...) {
        _failed.store(true, std::memory_order_relaxed);
        logger->error("Unexpected error processing data files {}", _path.string());
    }
}

}  // namespace dtp
