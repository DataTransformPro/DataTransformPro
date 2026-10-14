#ifndef DTP_INPUTCONVERSION_H
#define DTP_INPUTCONVERSION_H
#include <vector>

#include "InputMapping.h"

namespace dtp {

// mapping for each column
class InputConversion {
    std::vector<InputMapping> _mappings;

   public:
    InputConversion() = default;

    ~InputConversion() = default;

    InputConversion(const InputConversion&) = default;

    InputConversion(InputConversion&&) noexcept = default;

    InputConversion& operator=(const InputConversion&) = default;

    InputConversion& operator=(InputConversion&&) noexcept = default;

    bool operator==(const InputConversion& other) const = default;

    bool empty() const;

    void addMapping(size32 col, ColumnType input, ColumnType output, const std::string& dateFormat);

    void addMapping(const InputMapping& mapping);

    const std::vector<InputMapping>& mappings() const;
};

using InputConversionPtr = std::shared_ptr<InputConversion>;

}  // namespace dtp

#endif
