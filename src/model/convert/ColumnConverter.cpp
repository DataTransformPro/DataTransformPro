#include "ColumnConverter.h"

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

ColumnConverter::ColumnConverter(const std::string& columnName, unsigned columnIndex) : _columnName(columnName), _columnIndex(columnIndex) {
}

void ColumnConverter::saveCommon(nlohmann::ordered_json& json, const char* type) const {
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

        if (type == DateColumnConverter::CONVERTER_DATE) return DateColumnConverter::loadInstance(json);
        if (type == StringColumnConverter::CONVERTER_STRING) return StringColumnConverter::loadInstance(json);
        if (type == IntegerColumnConverter::CONVERTER_INTEGER) return IntegerColumnConverter::loadInstance(json);
        if (type == CategoryColumnConverter::CONVERTER_CATEGORY) return CategoryColumnConverter::loadInstance(json);
        if (type == RealColumnConverter::CONVERTER_REAL) return RealColumnConverter::loadInstance(json);
        if (type == BooleanColumnConverter::CONVERTER_BOOLEAN) return BooleanColumnConverter::loadInstance(json);
        if (type == NAColumnConverter::CONVERTER_NA) return NAColumnConverter::loadInstance(json);
    } catch (const nlohmann::json::exception& err) {
        const std::string msg = formatString("Malformed column converter [{}]: {}", type, err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
    // default to no converter, but log warning
    logger->warn("Unknown converter type: {} resulted in no converter created", type);
    return nullptr;
}

const std::string& ColumnConverter::columnName() const
{
    return _columnName;
}

unsigned ColumnConverter::columnIndex() const
{
    return _columnIndex;
}

}  // namespace dtp
