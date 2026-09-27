#include "Row.h"

#include <spdlog/sinks/basic_file_sink.h>

#include <QDateTime>
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("Row", LOG_FILE());

Row::Row(size32 colCount) {
    _fields.resize(colCount);
}

size_t Row::size() const {
    return _fields.size();
}

const std::vector<std::string_view>& Row::fields() const {
    static const std::vector<std::string_view> empty;
    return isValid() ? _fields : empty;
}

void Row::setValidityToken(std::shared_ptr<const std::atomic<bool>> token) {
    _validity = std::move(token);
}

bool Row::isValid() const {
    return !_validity || _validity->load(std::memory_order_acquire);
}

std::string_view Row::operator[](size_t i) const {
    if (!isValid() || i >= _fields.size()) {
        return std::string_view();
    }
    return _fields[i];
}

std::vector<QString> Row::toQString() const {
    std::vector<QString> result;
    if (!isValid()) {
        logger->warn("Row::toQString: row is stale - its MemoryMap buffer has been unmapped/rewritten since this row was read");
        return result;
    }
    result.reserve(_fields.size());
    for (const std::string_view& field : _fields) {
        if (field.data() == nullptr) {
            result.emplace_back(QString());
        } else {
            result.emplace_back(QString::fromUtf8(field.data(), field.size()));
        }
    }
    return result;
}

std::vector<std::string> Row::toString() const {
    std::vector<std::string> result;
    if (!isValid()) {
        logger->warn("Row::toString: row is stale - its MemoryMap buffer has been unmapped/rewritten since this row was read");
        return result;
    }
    result.reserve(_fields.size());
    for (const std::string_view& field : _fields) {
        if (field.data() == nullptr) {
            result.emplace_back(std::string());
        } else {
            result.emplace_back(std::string(field.data(), field.size()));
        }
    }
    return result;
}

void Row::clear() {
    _fields.clear();
}

std::string Row::str(size_t i) const {
    if (i >= _fields.size()) {
        throw std::out_of_range("row index out of range: " + std::to_string(i));
    }
    if (!isValid()) {
        logger->warn("Row::str: row is stale - its MemoryMap buffer has been unmapped/rewritten since this row was read");
        return "";
    }
    if (_fields[i].data() == nullptr) {
        logger->warn("Field Atom at row index {} is null", i);
        return "";
    }
    std::string_view s = _fields[i];
    return std::string(s.data(), s.size());
}

void Row::appendAtom(std::string_view atom) {
    _fields.emplace_back(atom);
}

}  // namespace dtp
