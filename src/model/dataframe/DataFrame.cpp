#include "DataFrame.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "core/Preference.h"
#include "core/PubSub.h"
#include "core/StrUtil.h"
#include "io/Directory.h"
#include "model/LoadException.h"
#include "model/PreferenceUpdatedMessage.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrame", LOG_FILE());

DataFrame::DataFrame(const Id& id, const std::filesystem::path& path,
                     UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(id), _path(path), _niceName(path.stem().string()), _preferences(std::move(preferences)) {
    init();
}

DataFrame::DataFrame(const std::filesystem::path& path, UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(generateId("d")), _path(path), _niceName(path.stem().string()), _preferences(std::move(preferences)) {
    init();
}

DataFrame::DataFrame(const std::string& name, UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(generateId("d")), _path(""), _niceName(name), _preferences(std::move(preferences)) {
    init();
}

DataFrame::DataFrame(const char* name, const UserPreferenceListPtr& preferences) : DataFrame(std::string(name), preferences) {
}

void DataFrame::init() {
    initSubcriptions();
    initProcessingFlags();
}

void DataFrame::initSubcriptions() {
    PubSub::instance()->subscribe(PreferenceUpdatedMessage::typeID, this);
}

void DataFrame::initProcessingFlags() {
    if (_preferences != nullptr) {
        const UserPreferencePtr showQuotes = _preferences->preference(PREF_CAT_DISPLAY, PREF_FIELD_SHOW_QUOTES);
        if (showQuotes)
            _showQuotes.store(showQuotes->valueAsBoolean(), std::memory_order_relaxed);
        else
            _showQuotes.store(true, std::memory_order_relaxed);  // sensible default
    } else {
        logger->warn("DataFrame {} preferences are null so not stripping quotes or other things.", _niceName);
    }
}

void DataFrame::handleMessage(Message& msg) {
    switch (msg.id()) {
        case PreferenceUpdatedMessage::typeID: {
            const PreferenceUpdatedMessage& pm = dynamic_cast<const PreferenceUpdatedMessage&>(msg);
            if (_preferences != nullptr) {
                for (const auto& pref : pm.updatedPreferences()) {
                    _preferences->updatePreference(pref);
                }
                initProcessingFlags();
            }
            break;
        }
    }
}

// do not set meta data here - that comes from user.
void DataFrame::load(const std::atomic<bool>* cancelRequested) {
    if (!_metadata) throw LoadException("Metadata must be set before loading a data frame");
    try {
        const QString path = QString::fromStdString(_path.string());
        auto map = std::make_shared<MemoryMap>(_preferences, _metadata);
        if (!map->loadFile(path, _metadata->hasHeader(), cancelRequested)) {
            // a cancel is not a failure - the caller re-checks cancelRequested
            if (cancelRequested && cancelRequested->load(std::memory_order_relaxed)) return;
            throw LoadException("Failed to load dataframe from file: " + _path.string());
        }
        _map = std::move(map);
    } catch (std::exception& e) {
        logger->error("Error loading DataFrame from file {}: {}", _path.string(), e.what());
        throw;
    }
}

bool DataFrame::isLoaded() const {
    return _map != nullptr;
}

DataFrame::~DataFrame() {
    PubSub::instance()->unsubscribe(PreferenceUpdatedMessage::typeID, this);
    logger->debug("dataframe destroyed: {}", _niceName);
}

bool DataFrame::row(size64 rowIdx, std::vector<std::string_view>& rows) const {
    if (!_map) {
        rows.clear();
        return false;
    }
    return _map->row(rows, rowIdx);
}

bool DataFrame::row(size64 rowIdx, const RowPtr& rows) const {
    if (!_map) {
        rows->clear();
        return false;
    }
    return _map->row(rows, rowIdx);
}

// only for filter frame creation - specific use case
const std::string& DataFrame::columnName(size64 col) const {
    if (!_map || _map->columnCount() <= col) {
        return EMPTY_STRING;
    }
    return _map->columnName(col);
}

const std::vector<std::string>& DataFrame::columnNames() const {
    static const std::vector<std::string> noColumns;
    return _map ? _map->columnNames() : noColumns;
}

void DataFrame::setMetadata(const DataFrameMetadataPtr& meta) {
    assert(meta != nullptr && "Metadata is null");
    _metadata = meta;
}

std::string_view DataFrame::operator()(size64 col, size64 row) const {
    return at(col, row);
}

std::string_view DataFrame::at(size64 col, size64 row) const {
    if (!_map || col >= _map->columnCount() || row >= _map->rowCount()) {
        return std::string_view{};
    }
    std::string_view view = _map->at(col, row);
    if (!_showQuotes.load(std::memory_order_relaxed)) view = strutil::stripMatchingQuotes(view);
    return view;
}

size64 DataFrame::columnCount() const {
    return _map ? _map->columnCount() : 0;
}

size32 DataFrame::estimateColumnWidth(size64 col) const {
    return _map ? _map->estimateColumnWidth(col) : 0;
}

DataFrameMetadataPtr DataFrame::metadata() const {
    return _metadata;
}

const UserPreferenceListPtr& DataFrame::preferences() const {
    return _preferences;
}

size64 DataFrame::rowCount() const {
    return _map ? _map->rowCount() : 0;
}

const std::string& DataFrame::name() const {
    return _niceName;
}

std::string DataFrame::file() const {
    return std::filesystem::absolute(_path).string();
}

const std::filesystem::path& DataFrame::filePath() const {
    return _path;
}

const Id& DataFrame::id() const {
    return _id;
}

}  // namespace dtp
