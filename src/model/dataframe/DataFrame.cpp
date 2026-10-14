#include "DataFrame.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "Conversion.h"
#include "core/Preference.h"
#include "core/PubSub.h"
#include "core/StrUtil.h"
#include "io/Directory.h"
#include "model/LoadException.h"
#include "model/PreferenceUpdatedMessage.h"
#include "qt/FilterTable.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrame", LOG_FILE());

DataFrame::DataFrame(const Id& id, const std::filesystem::path& path,
                     UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(id), _path(path), _niceName(path.stem().string()), _preferences(std::move(preferences)) {
    init(true);
}

DataFrame::DataFrame(const std::filesystem::path& path, UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(generateId("d")), _path(path), _niceName(path.stem().string()), _preferences(std::move(preferences)) {
    init(true);
}

DataFrame::DataFrame(const std::string& name, UserPreferenceListPtr preferences)  // NOLINT(performance-unnecessary-value-param)
    : _id(generateId("d")), _path(""), _niceName(name), _preferences(std::move(preferences)) {
    init(true);
}

// NOLINT(performance-unnecessary-value-param)
DataFrame::DataFrame(const char* name, const UserPreferenceListPtr& preferences) : DataFrame(std::string(name), preferences) {
}

DataFrame::DataFrame(const std::filesystem::path& path, const std::string& name, bool rowId, UserPreferenceListPtr preferences)
    : _id(generateId("d")), _path(path), _niceName(name), _preferences(std::move(preferences)) {
    init(rowId);
}

void DataFrame::init(bool hasRowId) {
    _hasRowId = hasRowId;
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

void DataFrame::handleMessage(Message* msg) {
    if (msg == nullptr) {
        logger->error("PubSubMessage was null");
        return;
    }
    switch (msg->id()) {
        case PreferenceUpdatedMessage::typeID: {
            const PreferenceUpdatedMessage* pm = dynamic_cast<PreferenceUpdatedMessage*>(msg);
            if (pm == nullptr) return;
            if (_preferences != nullptr) {
                for (const auto& pref : pm->updatedPreferences()) {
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
        _map = std::make_shared<MemoryMap>(_preferences, _metadata);
        if (!_map->loadFile(path, _metadata->hasHeader(), cancelRequested)) {
            // a cancel is not a failure - the caller re-checks cancelRequested
            if (cancelRequested && cancelRequested->load(std::memory_order_relaxed)) return;
            throw LoadException("Failed to load dataframe from file: " + _path.string());
        }
    } catch (std::exception& e) {
        logger->error("Error loading DataFrame from file {}: {}", _path.string(), e.what());
        throw;
    }
}

DataFrame::~DataFrame() {
    PubSub::instance()->unsubscribe(PreferenceUpdatedMessage::typeID, this);
    logger->debug("dataframe destroyed: {}", _niceName);
}

bool DataFrame::row(size64 rowIdx, std::vector<std::string_view>& rows) const {
    return _map->row(rows, rowIdx);
}

bool DataFrame::row(size64 rowIdx, const RowPtr& rows) const {
    return _map->row(rows, rowIdx);
}

// only for filter frame creation - specific use case
void DataFrame::setMemoryMap(MemoryMapPtr map) {
    if (_map) throw std::runtime_error("Memory map already set - error with creating filter dataframe");
    _map = std::move(map);
}

const std::string& DataFrame::columnName(size64 col) const {
    if (_map->columnCount() <= col) {
        return EMPTY_STRING;
    }
    return _map->columnName(col);
}

const std::vector<std::string>& DataFrame::columnNames() const {
    return _map->columnNames();
}

void DataFrame::addRow(const RowPtr& row) const {
    throw std::runtime_error("addRow not implemented");
}

void DataFrame::setMetadata(const DataFrameMetadataPtr& meta) {
    assert(meta != nullptr && "Metadata is null");
    _metadata = meta;
}

// 'row' will be row index of first item in 'block'
// returns number of rows added
size64 DataFrame::insertBlock(size64 rowIndex, const std::vector<RowPtr>& block) const {
    throw std::runtime_error("insertBlock not implemented");
}

void DataFrame::setHeader(const std::vector<std::string>& hdr) {
    throw std::runtime_error("setHeader not implemented");
}

std::string_view DataFrame::operator()(size64 col, size64 row) const {
    return at(col, row);
}

std::string_view DataFrame::at(size64 col, size64 row) const {
    if (col >= _map->columnCount() || row >= _map->rowCount()) {
        return std::string_view{};
    }
    std::string_view view = _map->at(col, row);
    if (!_showQuotes.load(std::memory_order_relaxed)) view = strutil::stripMatchingQuotes(view);
    return view;
}

size64 DataFrame::columnCount() const {
    return _map->columnCount();
}

void DataFrame::removeRows(size64 start, size64 count) const {
    throw std::runtime_error("removeRows not implemented");
}

size32 DataFrame::estimateColumnWidth(size64 col) const {
    return _map->estimateColumnWidth(col);
}

DataFrameMetadataPtr DataFrame::metadata() const {
    return _metadata;
}

const UserPreferenceListPtr& DataFrame::preferences() const {
    return _preferences;
}

size64 DataFrame::rowCount() const {
    return _map->rowCount();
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
