#ifndef DTP_FIELDSPEC_H
#define DTP_FIELDSPEC_H
#include "core/Id.h"
#include "model/dataframe/Column.h"

#include <memory>
#include <string>

namespace dtp {

/**
 * Design time spec for a dataframe field
 */
class FieldSpec {
    Id _id;
    std::string _name;
    ColumnType _type;

   public:
    FieldSpec(const std::string& name, ColumnType type);

    FieldSpec(const Id& id, const std::string& name, ColumnType type);

    ~FieldSpec() = default;

    FieldSpec(const FieldSpec& other);

    FieldSpec(FieldSpec&& other) noexcept;

    FieldSpec& operator=(const FieldSpec& other);

    FieldSpec& operator=(FieldSpec&& other) noexcept;

    const Id& id() const;

    const std::string& name() const;

    ColumnType type() const;
};

using FieldSpecsPtr = std::shared_ptr<FieldSpec>;

}  // namespace dtp

#endif
