#ifndef DTP_ROW_H
#define DTP_ROW_H

#include "Category.h"

#include <atomic>
#include <memory>
#include <vector>
#include "core/Global.h"
#include <QDateTime>

#include <string_view>

namespace dtp {

/**
 * read only view of a row of data.
 * Writing a row is not done for now due to messiness of
 * converting numeric values to a string view. Maybe another
 * class is required.
 */
class Row {
    std::vector<std::string_view> _fields;

    // Set by MemoryMap::row() to MemoryMap::validityToken() - stays true only while the
    // buffer this row's fields point into is still mapped. Null (the default) means this row
    // wasn't populated from a MemoryMap (e.g. built directly via appendAtom() in tests), so
    // there's nothing to go stale and it's always considered valid.
    std::shared_ptr<const std::atomic<bool>> _validity;

   public:
    Row() = default;
    explicit Row(size32 colCount);

    ~Row() = default;

    size_t size() const;

    const std::vector<std::string_view>& fields() const;

    void setValidityToken(std::shared_ptr<const std::atomic<bool>> token);

    // False once the MemoryMap this row was read from has unmapped or rewritten its buffer
    // (reload, edit-and-save, destruction, ...) - at that point every std::string_view in
    // _fields is a dangling pointer into freed memory, so callers must not read through it.
    bool isValid() const;

    void clear();

    void appendAtom(std::string_view atom);

    std::vector<QString> toQString() const;

    std::vector<std::string> toString() const;

    // read only for UI
    std::string_view operator[](size_t i) const;

    std::string str(size_t i) const;

    Row(const Row&) = delete;

    Row(Row&&) = delete;

    Row& operator=(const Row&) = delete;

    Row& operator=(Row&&) = delete;
};

using RowPtr = std::shared_ptr<Row>;
using RowData = std::vector<RowPtr>;

}  // namespace dtp

#endif
