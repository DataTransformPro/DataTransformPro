#include "ColumnConverter.h"

#include <string_view>

#include <spdlog/sinks/basic_file_sink.h>

#include "core/Format.h"
#include "io/Directory.h"
#include "model/LoadException.h"

#include "BooleanColumnConverter.h"
#include "CategoryColumnConverter.h"
#include "DateColumnConverter.h"
#include "IntegerColumnConverter.h"
#include "NAColumnConverter.h"
#include "RealColumnConverter.h"
#include "StringColumnConverter.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ColumnConverter", LOG_FILE());

namespace {

template <class T>
ColumnConverterPtr loadConverter(const nlohmann::json& json) {
    return T::loadInstance(json);
}

struct ConverterLoader {
    std::string_view type;
    ColumnConverterPtr (*load)(const nlohmann::json&);
};

// add new converter types here
constexpr ConverterLoader CONVERTER_LOADERS[] = {
    {DateColumnConverter::CONVERTER_DATE, &loadConverter<DateColumnConverter>},
    {StringColumnConverter::CONVERTER_STRING, &loadConverter<StringColumnConverter>},
    {IntegerColumnConverter::CONVERTER_INTEGER, &loadConverter<IntegerColumnConverter>},
    {CategoryColumnConverter::CONVERTER_CATEGORY, &loadConverter<CategoryColumnConverter>},
    {RealColumnConverter::CONVERTER_REAL, &loadConverter<RealColumnConverter>},
    {BooleanColumnConverter::CONVERTER_BOOLEAN, &loadConverter<BooleanColumnConverter>},
    {NAColumnConverter::CONVERTER_NA, &loadConverter<NAColumnConverter>},
};

}  // namespace

ColumnConverter::ColumnConverter(const std::string& columnName, unsigned columnIndex) : _columnName(columnName), _columnIndex(columnIndex) {
}

void ColumnConverter::saveCommon(nlohmann::ordered_json& json, std::string_view type) const {
    json[CONVERTER_TYPE] = type;
    json[CONVERTER_COLUMN_INDEX] = _columnIndex;
    json[CONVERTER_COLUMN_NAME] = _columnName;
}

ColumnConverter::Common ColumnConverter::loadCommon(const nlohmann::json& json) {
    return {json.at(CONVERTER_COLUMN_NAME).get<std::string>(), json.at(CONVERTER_COLUMN_INDEX).get<unsigned>()};
}

// factory method
// returns nullptr for missing/unknown converter type; throws LoadException if the converter json is malformed
ColumnConverterPtr ColumnConverter::load(const nlohmann::json& json) {
    if (!json.is_object() || !json.contains(CONVERTER_TYPE)) {
        logger->warn("Converter json has no [{}] entry - no converter created", CONVERTER_TYPE);
        return nullptr;
    }

    std::string type;
    try {
        type = json.at(CONVERTER_TYPE).get<std::string>();

        for (const auto& loader : CONVERTER_LOADERS) {
            if (type == loader.type) return loader.load(json);
        }
    } catch (const nlohmann::json::exception& err) {
        const std::string msg = formatString("Malformed column converter [{}]: {}", type, err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
    // default to no converter, but log warning
    logger->warn("Unknown converter type: {} resulted in no converter created", type);
    return nullptr;
}

const std::string& ColumnConverter::columnName() const {
    return _columnName;
}

unsigned ColumnConverter::columnIndex() const {
    return _columnIndex;
}

}  // namespace dtp
