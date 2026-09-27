#include "DateColumnConverter.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DateColumnConverter", LOG_FILE());

constexpr std::string_view CONVERTER_DATE_INPUT = "dateFormat";

DateColumnConverter::DateColumnConverter(const std::string& columnName, unsigned columnIndex)
    : ColumnConverter(columnName, columnIndex), _inputFormat("yyyy-MM-dd HH:mm:ss") {
}

DateColumnConverter::DateColumnConverter(const std::string& columnName, unsigned columnIndex, const QString& input)
    : ColumnConverter(columnName, columnIndex), _inputFormat(input) {
}

// assign() into the reused _buffer rather than building a fresh QString per cell - it only
// allocates when a cell is longer than any seen so far, which matters over millions of rows
const ConvertValue<QDateTime>& DateColumnConverter::transformCell(const char* input) {
    _buffer.assign(QUtf8StringView(input));
    transform(_buffer);
    return _value;
}

const ConvertValue<QDateTime>& DateColumnConverter::transformCell(const std::string& input) {
    _buffer.assign(QUtf8StringView(input));
    transform(_buffer);
    return _value;
}

void DateColumnConverter::transform(const QString& input) {
    // Future optimization: this apparently builds a QDateTimeParser internally and its section list on every call
    QDateTime qdt = QDateTime::fromString(input, _inputFormat);

    if (qdt.isValid()) {
        _value.setValue(std::move(qdt));
    } else {
        // only log first error - there could be millions of log entries otherwise
        if (!_hasLoggedError) {
            logger->error("Error parsing date: [{}] using format: [{}]", input.toStdString(), _inputFormat.toStdString());
            _hasLoggedError = true;
        }
        _value.setNA();
    }
}

void DateColumnConverter::setInputFormat(const std::string& inputFormat) {
    _inputFormat = QString::fromStdString(inputFormat);
}

void DateColumnConverter::save(nlohmann::ordered_json& json) const {
    saveCommon(json, CONVERTER_DATE);
    json[CONVERTER_DATE_INPUT] = _inputFormat.toStdString();
}

DateColumnConverterPtr DateColumnConverter::loadInstance(const nlohmann::json& json) {
    const auto [columnName, index] = loadCommon(json);
    QString inputFormat = QString::fromStdString(json.at(CONVERTER_DATE_INPUT));
    DateColumnConverterPtr converter = std::make_shared<DateColumnConverter>(columnName, index, inputFormat);
    return converter;
}

}  // namespace dtp
