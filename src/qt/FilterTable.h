#ifndef DTP_FILTERTABLE_H
#define DTP_FILTERTABLE_H
#include <QString>

#include <memory>
#include <string>
#include <vector>

#include "core/Global.h"

namespace dtp {
/**
 * Use this for for filter table view rather than DataFrame, as it only has a single row
 */
class FilterTable {
    std::vector<QString> _header;
    std::vector<QString> _data;

   public:
    explicit FilterTable(const std::vector<std::string>& columnNames);
    ~FilterTable() = default;

    QString header(size32 col) const {
        if (col >= _header.size()) return QString();
        return _header[col];
    }

    QString filterValue(size32 col) const;

    void setFilterValue(size32 col, const QString& value);

    void clearValues();

    size32 columnCount() const {
        return _header.size();
    }

    FilterTable(const FilterTable&) = delete;

    FilterTable(FilterTable&&) = delete;

    FilterTable& operator=(const FilterTable&) = delete;

    FilterTable& operator=(FilterTable&&) = delete;
};

using FilterTablePtr = std::shared_ptr<FilterTable>;
}  // namespace dtp
#endif
