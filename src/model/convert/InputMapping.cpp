#include "InputMapping.h"

#include <utility>

#include "BooleanColumnConverter.h"
#include "CategoryColumnConverter.h"
#include "DateColumnConverter.h"
#include "IntegerColumnConverter.h"
#include "NAColumnConverter.h"
#include "RealColumnConverter.h"
#include "StringColumnConverter.h"

namespace dtp {

InputMapping::InputMapping(size32 col, ColumnType input, ColumnType output, const std::string& dateFormat)
    : _column(col), _input(input), _output(output), _dateFormat(QString::fromStdString(dateFormat)) {
}

ColumnConverterPtr InputMapping::converter() const {
    switch (_output) {
        case booleanColumn:
            return std::make_shared<BooleanColumnConverter>("", _column);
        case integerColumn:
            return std::make_shared<IntegerColumnConverter>("", _column);
        case realColumn:
            return std::make_shared<RealColumnConverter>("", _column);
        case categoryColumn:
            return std::make_shared<CategoryColumnConverter>("", _column);
        case characterColumn:
            return std::make_shared<StringColumnConverter>("", _column);
        case dateColumn:
            return std::make_shared<DateColumnConverter>("", _column, _dateFormat);
        case NAColumn:
            return std::make_shared<NAColumnConverter>("", _column);
        default:
            return nullptr;
    }
}

bool InputMapping::operator==(const InputMapping& other) const {
    return _column == other._column && _input == other._input && _output == other._output && _dateFormat == other._dateFormat;
}

}  // namespace dtp
