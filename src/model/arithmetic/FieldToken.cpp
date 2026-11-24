#include "FieldToken.h"

namespace dtp {

FieldToken::FieldToken(const Id& id) : _id(id) {
}

const Id& FieldToken::id() const {
    return _id;
}

}  // namespace dtp