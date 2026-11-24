#ifndef DTP_FIELDTOKEN_H
#define DTP_FIELDTOKEN_H
#include "FormulaToken.h"
#include "core/Id.h"

namespace dtp {

class FieldToken : public FormulaToken {
    Id _id;

   public:
    explicit FieldToken(const Id& id);

    ~FieldToken() override = default;

    const Id& id() const;

    FieldToken(const FieldToken&) = delete;

    FieldToken(FieldToken&&) = delete;

    FieldToken& operator=(const FieldToken&) = delete;

    FieldToken& operator=(FieldToken&&) = delete;
};

}  // namespace dtp

#endif
