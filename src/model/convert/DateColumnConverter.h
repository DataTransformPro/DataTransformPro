#ifndef DTP_DATECOLUMNTRANSFORM_H
#define DTP_DATECOLUMNTRANSFORM_H
#include "ColumnConverter.h"

#include "ConvertValue.h"

#include <QDateTime>
#include <QString>

namespace dtp {

class DateColumnConverter;

using DateColumnConverterPtr = std::shared_ptr<DateColumnConverter>;

/**
 * The user will pick date format for us so we don't have to guess whether a field is a date or not
 */
class DateColumnConverter : public ColumnConverter {
    ConvertValue<QDateTime> _value;
    QString _inputFormat;  // Qt input format
    QString _buffer;       // reused across cells so transformCell() doesn't allocate per row
    bool _hasLoggedError = false;

   public:
    DateColumnConverter(const std::string& columnName, unsigned columnIndex);

    DateColumnConverter(const std::string& columnName, unsigned columnIndex, const QString& input);

    ~DateColumnConverter() override = default;

    const QString& inputFormat() const {
        return _inputFormat;
    }

    void setInputFormat(const QString& inputFormat);

    const ConvertValue<QDateTime>& transformCell(const char* input);

    const ConvertValue<QDateTime>& transformCell(const std::string& input);

    void save(nlohmann::ordered_json& json) const override;

    static DateColumnConverterPtr loadInstance(const nlohmann::json& json);

    ColumnType cellType() const override {
        return dateColumn;
    }

    static constexpr std::string_view CONVERTER_DATE = "date";

   private:
    void transform(const QString& input);

   public:
    DateColumnConverter(const DateColumnConverter&) = delete;
    DateColumnConverter(DateColumnConverter&&) = delete;
    DateColumnConverter& operator=(const DateColumnConverter&) = delete;
    DateColumnConverter& operator=(DateColumnConverter&&) = delete;
};

}  // namespace dtp

#endif
