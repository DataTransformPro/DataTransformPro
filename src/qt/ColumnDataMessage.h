#ifndef DTP_COLUMNDATAMESSAGE_H
#define DTP_COLUMNDATAMESSAGE_H
#include "core/Id.h"
#include "core/Message.h"

namespace dtp {

/**
 * Common storage/ctor for the per-column result messages published by
 * DataframeStatsCache (statistics/KDE results for a single dataframe column).
 * Derived classes add their own typeID and a type-appropriately-named
 * accessor wrapping value().
 */
template <typename T>
class ColumnDataMessage : public Message {
   protected:
    Id _dataframe;
    size32 _column;
    T _value;

   public:
    ColumnDataMessage(const Id& dataframe, size32 column, const T& value, unsigned typeId) : _dataframe(dataframe), _column(column), _value(value) {
        setId(typeId);
    }

    ~ColumnDataMessage() override = default;

    const Id& dataframe() const {
        return _dataframe;
    }

    size32 column() const {
        return _column;
    }

    T value() const {
        return _value;
    }

    ColumnDataMessage(const ColumnDataMessage&) = delete;

    ColumnDataMessage(ColumnDataMessage&&) = delete;

    ColumnDataMessage& operator=(const ColumnDataMessage&) = delete;

    ColumnDataMessage& operator=(ColumnDataMessage&&) = delete;
};

}  // namespace dtp

#endif
