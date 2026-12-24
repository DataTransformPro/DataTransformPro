#include "CsvWriter.h"

#include "core/AppException.h"
#include "io/Directory.h"

namespace dtp {

namespace {
// true if field is wrapped in quotes, and each quote inside it is doubled
bool isQuotedField(std::string_view field) {
    if (field.size() < 2 || field.front() != '"' || field.back() != '"') return false;
    const std::string_view content = field.substr(1, field.size() - 2);
    for (size_t i = 0; i < content.size(); ++i) {
        if (content[i] != '"') continue;
        if (i + 1 == content.size() || content[i + 1] != '"') return false;
        ++i;  // skip the second quote of the pair
    }
    return true;
}
}  // namespace

// binary: line ends are "\n" on every platform
CsvWriter::CsvWriter(const std::filesystem::path& path) : _path(path), _out(path, std::ios::binary | std::ios::app) {
    if (!_out) throw AppException("Cannot open CSV file for writing: " + _path.string());
}

void CsvWriter::writeRow(std::span<const std::string> fields) {
    requireOpen();
    if (fields.empty()) return;
    writeField(fields.front());
    for (const std::string& field : fields.subspan(1)) {
        _out << DELIM_COMMA;
        writeField(field);
    }
    endRow();
}

void CsvWriter::writeRow(std::span<const std::string_view> fields) {
    requireOpen();
    if (fields.empty()) return;
    writeField(fields.front());
    for (const std::string_view field : fields.subspan(1)) {
        _out << DELIM_COMMA;
        writeField(field);
    }
    endRow();
}

void CsvWriter::close() {
    if (!_out.is_open()) return;
    _out.close();
    if (!_out) throw AppException("Cannot write CSV file: " + _path.string());
}

size64 CsvWriter::rowsWritten() const {
    return _rowsWritten;
}

const std::filesystem::path& CsvWriter::path() const {
    return _path;
}

void CsvWriter::requireOpen() const {
    if (!_out.is_open()) throw AppException("CSV writer is closed: " + _path.string());
}

void CsvWriter::writeField(std::string_view field) {
    if (field.find_first_of(",\"\r\n") == std::string_view::npos || isQuotedField(field)) {
        _out << field;
        return;
    }
    _out << '"';
    for (const char c : field) {
        if (c == '"') _out << '"';
        _out << c;
    }
    _out << '"';
}

void CsvWriter::endRow() {
    _out << '\n';
    if (!_out) throw AppException("Cannot write CSV file: " + _path.string());
    ++_rowsWritten;
}

}  // namespace dtp
