#ifndef DTP_FIELDTOKEN_H
#define DTP_FIELDTOKEN_H
#include "core/Id.h"

namespace dtp {

class FieldToken {
    Id _id;

   public:
    explicit FieldToken(const Id& id);

    ~FieldToken() = default;

    const Id& id() const;

    FieldToken(const FieldToken&) = default;

    FieldToken(FieldToken&&) = default;

    FieldToken& operator=(const FieldToken&) = default;

    FieldToken& operator=(FieldToken&&) = default;
};

}  // namespace dtp

#endif
