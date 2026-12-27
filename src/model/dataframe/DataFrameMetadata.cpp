#include "DataFrameMetadata.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"
#include "model/LoadException.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataFrameMetadata", LOG_FILE());

constexpr std::string_view COLUMN_CONVERTERS = "columnConverters";
constexpr std::string_view DELIMITER = "delimiter";
constexpr std::string_view HAS_HEADER = "header";
constexpr std::string_view COLUMN_TYPES = "columns";

constexpr std::string_view SINGLE_COLUMN_INDEX = "index";
constexpr std::string_view SINGLE_COLUMN_TYPE = "type";

constexpr std::string_view CODE_DELIM_COMMA = "DELIM_COMMA";
constexpr std::string_view CODE_DELIM_TAB = "DELIM_TAB";
constexpr std::string_view CODE_DELIM_PIPE = "DELIM_PIPE";

DataFrameMetadata::DataFrameMetadata(size32 columns) {
    // allocate each column a slot, event though they might be empty - faster access O(1)
    setColumns(columns);
}

ColumnType DataFrameMetadata::columnType(size32 col) const {
    if (col < _columnTypes.size()) return _columnTypes[col];
    return unknownColumn;
}

void DataFrameMetadata::setColumnType(size32 col, ColumnType type) {
    if (col < _columnTypes.size()) _columnTypes[col] = type;
}

void DataFrameMetadata::setDelimiter(const std::string& delimiter) {
    _delimiter = delimiter;
}

ColumnConverterPtr DataFrameMetadata::columnConverter(size32 col) const {
    auto it = _columnConverters.find(col);
    return it != _columnConverters.end() ? it->second : nullptr;
}

void DataFrameMetadata::setColumnConverter(size32 col, const ColumnConverterPtr& converter) {
    _columnConverters[col] = converter;
}

void DataFrameMetadata::setColumnCategory(size32 col, const CategoryPtr& category) {
    if (col < _columnCategories.size()) _columnCategories[col] = category;
}

CategoryPtr DataFrameMetadata::columnCategory(size32 col) const {
    if (col < _columnCategories.size()) return _columnCategories[col];
    return nullptr;
}

// visitor is the source of truth for columns - count and type. Update metadata accordingly
// TODO what if user choice is different
void DataFrameMetadata::setupColumnTypes(const ColumnTypeAtomVisitor& visitor) {
    setColumns(visitor.columns());
    for (size32 i = 0; i < visitor.columns(); i++) {  // row 0 is not rownum for now
        _columnTypes[i] = visitor.columnType(i);
    }
}

void DataFrameMetadata::addMetadataConverters(const InputConversionPtr& conversion) {
    if (conversion == nullptr) return;

    for (const InputMapping& map : conversion->mappings()) {
        ColumnConverterPtr conv = map.converter();
        _columnConverters[map.column()] = conv;
    }
}

// saves header flag, delimiter, column types and column converters
void DataFrameMetadata::save(nlohmann::ordered_json& json) const {
    json[HAS_HEADER] = _hasHeader;
    json[DELIMITER] = encodeDelimiter();

    // column types
    nlohmann::ordered_json columnArray = nlohmann::json::array();
    size32 i = 0;
    for (auto type : _columnTypes) {
        nlohmann::ordered_json columnJson = nlohmann::ordered_json();
        columnJson[SINGLE_COLUMN_INDEX] = i++;
        columnJson[SINGLE_COLUMN_TYPE] = type;
        columnArray.push_back(columnJson);
    }
    json[COLUMN_TYPES] = columnArray;

    // converters
    nlohmann::ordered_json converterArray = nlohmann::json::array();
    for (const auto& converter : _columnConverters | std::views::values) {
        if (converter == nullptr) continue;
        nlohmann::ordered_json converterJson = nlohmann::ordered_json();
        converter->save(converterJson);
        converterArray.push_back(converterJson);
    }
    json[COLUMN_CONVERTERS] = converterArray;
}

// always done once only
void DataFrameMetadata::load(const nlohmann::ordered_json& json) {
    try {
        _hasHeader = json.value(HAS_HEADER, true);
        _delimiter = decodeDelimiter(json.value(DELIMITER, CODE_DELIM_COMMA));

        // columns
        _columnTypes.clear();
        _columnCategories.clear();
        static const nlohmann::ordered_json EMPTY_ARRAY = nlohmann::ordered_json::array();
        const auto columnIt = json.find(COLUMN_TYPES);
        const nlohmann::ordered_json& columnArray = columnIt != json.end() ? *columnIt : EMPTY_ARRAY;
        setColumns(static_cast<size32>(columnArray.size()));
        size32 col = 0;
        for (const auto& columnJson : columnArray) {
            const ColumnType type = columnJson.at(SINGLE_COLUMN_TYPE);
            _columnTypes[col++] = type;
        }

        // converters
        const auto converterIt = json.find(COLUMN_CONVERTERS);
        const nlohmann::ordered_json& converterArray = converterIt != json.end() ? *converterIt : EMPTY_ARRAY;
        for (const auto& converterJson : converterArray) {
            try {
                ColumnConverterPtr converter = ColumnConverter::load(converterJson);
                if (converter != nullptr) {
                    _columnConverters[converter->columnIndex()] = converter;
                }
            } catch (const LoadException& e) {
                // already logged; skip this converter but keep the rest
                logger->warn("Skipping column converter: {}", e.what());
            }
        }
    } catch (std::exception& e) {
        // TODO try and recreate metadata froms scratch?
        logger->error("Failed to load column metadata: {}", e.what());
    }
}

void DataFrameMetadata::setColumns(size32 columns) {
    _columnTypes.resize(columns);
    _columnCategories.resize(columns);
}

void DataFrameMetadata::setHeader(bool header) {
    _hasHeader = header;
}

/**
 *
 * @return return false if ANY column types are unknown - default column type is string
 */
bool DataFrameMetadata::columnTypesKnown() const {
    if (_columnTypes.empty()) return false;
    for (auto& type : _columnTypes) {
        if (type == unknownColumn) return false;
    }
    return true;
}

std::string_view DataFrameMetadata::encodeDelimiter() const {
    if (_delimiter == DELIM_COMMA_STR) return CODE_DELIM_COMMA;
    if (_delimiter == DELIM_TAB_STR) return CODE_DELIM_TAB;
    if (_delimiter == DELIM_PIPE_STR) return CODE_DELIM_PIPE;

    // save custom delimiter as is
    return _delimiter;
}

std::string_view DataFrameMetadata::decodeDelimiter(std::string_view encodedDelim) {
    if (encodedDelim == CODE_DELIM_COMMA) return DELIM_COMMA_STR;
    if (encodedDelim == CODE_DELIM_TAB) return DELIM_TAB_STR;
    if (encodedDelim == CODE_DELIM_PIPE) return DELIM_PIPE_STR;

    // return custom delimiter as is
    return encodedDelim;
}

const std::string& DataFrameMetadata::delimiter() const {
    return _delimiter;
}

bool DataFrameMetadata::hasHeader() const {
    return _hasHeader;
}

bool DataFrameMetadata::isReady() const {
    return _ready.load(std::memory_order_acquire);
}

/**
 * Used to synchronize metadata loading with dataframe loading
 */
void DataFrameMetadata::markReady() {
    {
        // store under the mutex so a waiter can't check _ready, miss this store, then sleep
        const std::lock_guard lock(_readyMutex);
        _ready.store(true, std::memory_order_release);
    }
    _readyChanged.notify_all();
}

bool DataFrameMetadata::waitUntilReady(std::chrono::milliseconds timeout) const {
    std::unique_lock lock(_readyMutex);
    return _readyChanged.wait_for(lock, timeout, [this] { return isReady(); });
}

size32 DataFrameMetadata::columns() const {
    return _columnTypes.size();
}

size32 DataFrameMetadata::columnConverters() const {
    return _columnConverters.size();
}

}  // namespace dtp
