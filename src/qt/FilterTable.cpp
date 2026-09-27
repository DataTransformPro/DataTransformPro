#include "FilterTable.h"

namespace dtp {
FilterTable::FilterTable(const std::vector<std::string>& columnNames) {
    for (const auto& name : columnNames) {
        _header.push_back(QString::fromStdString(name));
        _data.push_back(QString());
    }
}

void FilterTable::clearValues() {
    for (int i = 0; i < _data.size(); i++) {
        _data[i] = "";
    }
}

void FilterTable::setFilterValue(size32 col, const QString& value) {
    if (col >= _data.size()) return;
    _data[col] = value;
}

QString FilterTable::filterValue(size32 col) const {
    if (col >= _data.size()) return QString();

    return _data[col];
}
}  // namespace dtp