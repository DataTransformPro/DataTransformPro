#ifndef DTP_INPUTMAPPING_H
#define DTP_INPUTMAPPING_H
#include <vector>

#include "ColumnConverter.h"
#include "core/Global.h"
#include "model/dataframe/Column.h"

namespace dtp {

class InputMapping {
    size32 _column;
    ColumnType _input;
    ColumnType _output;
    QString _dateFormat;  // optional

   public:
    InputMapping(size32 col, ColumnType input, ColumnType output, const std::string& dateFormat = "");

    InputMapping(const InputMapping&) = default;

    InputMapping& operator=(const InputMapping&) = default;

    InputMapping(InputMapping&&) noexcept = default;

    InputMapping& operator=(InputMapping&&) noexcept = default;

    ~InputMapping() = default;

    [[nodiscard]] size32 column() const {
        return _column;
    }

    [[nodiscard]] ColumnType input() const {
        return _input;
    }

    [[nodiscard]] ColumnType output() const {
        return _output;
    }

    [[nodiscard]] const QString& dateFormat() const {
        return _dateFormat;
    }

    ColumnConverterPtr converter() const;

    bool operator==(const InputMapping& other) const;
};

using InputMappingPtr = std::shared_ptr<InputMapping>;

}  // namespace dtp

#endif
