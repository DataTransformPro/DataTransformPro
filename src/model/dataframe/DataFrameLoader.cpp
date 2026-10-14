#include "DataFrameLoader.h"
#include <filesystem>
#include <spdlog/sinks/basic_file_sink.h>

#include "DataFrameMessage.h"
#include "DataFrameMetadata.h"
#include "core/PubSub.h"
#include "worker/DataFrameDataThread.h"
#include "io/Directory.h"

namespace dtp {

static auto loaderlog = spdlog::basic_logger_mt("DataFrameLoader", LOG_FILE());

namespace fs = std::filesystem;

DataFrameLoader::DataFrameLoader(const std::filesystem::path& path, const DataFrameMetadataPtr& meta, const UserPreferenceListPtr& prefs,
                                 const InputConversionPtr& conversion)
    : _path(path), _metadata(meta), _preferences(prefs) {
    _dataFrameDataThread = std::make_shared<DataFrameDataThread>(_path, conversion);
}

DataFrameLoader::~DataFrameLoader() {
    // dataThread() hands out shared ownership, so the thread may outlive this loader - stop it
    // explicitly rather than relying on its destructor.
    loaderlog->debug("Shutting down dataFrameDataThread for loader {}", _path.filename().string());
    _dataFrameDataThread->shutdown();
}

// load big or small Dataframes from config - so use the Id if present
// TODO assumes header exists
void DataFrameLoader::spawn(const Id& id) {
    loaderlog->debug("Processing dataframe: {}", _path.string());
    if (id == NO_ID)
        _dataFrame = std::make_shared<DataFrame>(_path, _preferences);
    else
        _dataFrame = std::make_shared<DataFrame>(id, _path, _preferences);
    _dataFrame->setMetadata(_metadata);
    _dataFrameDataThread->setDataFrame(_dataFrame);

    connect(_dataFrameDataThread.get(), &DataFrameDataThread::complete, this, &DataFrameLoader::dataFrameThreadFinished);
    // spawn thread to get full dataframe details
    _dataFrameDataThread->start();
}

const std::shared_ptr<DataFrameDataThread>& DataFrameLoader::dataThread() const {
    return _dataFrameDataThread;
}

DataFramePtr DataFrameLoader::dataFrame() const {
    return _dataFrame;
}

// Only meaningful once hasCompleted() is true - see DataFrameDataThread::failed().
bool DataFrameLoader::loadFailed() const {
    return _dataFrameDataThread->failed();
}

// Q_SLOTS

void DataFrameLoader::dataFrameThreadFinished(const DataFramePtr& df) {
    setCompleted();

    // publish
    DataFrameLoadedMessage msg(df);
    PubSub::instance()->publish(msg);
    loaderlog->debug("dataFrameDataThread complete for file {}", _path.filename().string());
}

bool DataFrameLoader::hasCompleted() const {
    // Also check the thread's own state: QThread::isFinished() becomes true as soon
    // as run() returns, so this returns true even when no Qt event loop is running to
    // dispatch the queued slot call.
    return _hasCompleted.load() || (_dataFrameDataThread && _dataFrameDataThread->isFinished());
}

// When the thread finishes:
void DataFrameLoader::setCompleted() {
    _hasCompleted.store(true);  // Explicitly store the value
}

}  // namespace dtp
