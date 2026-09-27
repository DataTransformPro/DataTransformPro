#include "MemoryMap.h"

#include <QDir>
#include <QSaveFile>
#include <spdlog/sinks/basic_file_sink.h>

#include "DataFrame.h"
#include "core/StrUtil.h"
#include "model/dataframe/FastParser.h"
#include "io/Directory.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("MemoryMap", LOG_FILE());

// -- Serialization helpers --

// Shared RFC 4180 field-quoting rule, over std::string_view so both the QString/QByteArray
// and std::string serialization paths below can call into a single implementation instead
// of each keeping its own copy.
//
// `value` is the field's logical content, not CSV-encoded text - a leading/trailing '"' is
// just data, not a sign the field is "already quoted", so it must not be special-cased here.
// Quoting is needed solely when the content contains a character RFC 4180 requires escaping;
// appendQuotedCsvField() below then doubles any embedded '"' when it wraps the field.
static bool needsCsvQuoting(std::string_view value) {
    for (char c : value) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') return true;
    }
    return false;
}

// Appends `value` to `out`, wrapped in double quotes with any embedded double-quote escaped
// as "" per RFC 4180. Caller must have already established that quoting is needed.
static void appendQuotedCsvField(std::string_view value, std::string& out) {
    out.push_back('"');
    for (char c : value) {
        if (c == '"') out.push_back('"');
        out.push_back(c);
    }
    out.push_back('"');
}

// Serializes a single field value to RFC 4180 CSV bytes.
static QByteArray serializeField(const QString& value) {
    QByteArray utf8 = value.toUtf8();
    if (!needsCsvQuoting(std::string_view(utf8.constData(), utf8.size()))) return utf8;

    std::string quoted;
    quoted.reserve(utf8.size() + 4);
    appendQuotedCsvField(std::string_view(utf8.constData(), utf8.size()), quoted);
    return QByteArray(quoted.data(), static_cast<qsizetype>(quoted.size()));
}

// Declared in MemoryMap.h.
void serializeFieldStd(std::string& value) {
    if (!needsCsvQuoting(value)) return;

    std::string quoted;
    quoted.reserve(value.size() + 4);
    appendQuotedCsvField(value, quoted);
    value = std::move(quoted);
}

// Serializes a complete row (LF-terminated).
static QByteArray serializeRow(const std::vector<QString>& fields) {
    QByteArray bytes;
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) bytes.append(',');
        bytes.append(serializeField(fields[i]));
    }
    bytes.append('\n');
    return bytes;
}

// TODO does char handle other languages?
static void serializeRow(const std::vector<std::string>& fields, std::vector<char>& bytes) {
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i > 0) bytes.push_back(',');
        const std::string& field = fields[i];
        if (needsCsvQuoting(field)) {
            std::string quoted;
            quoted.reserve(field.size() + 4);
            appendQuotedCsvField(field, quoted);
            bytes.insert(bytes.end(), quoted.begin(), quoted.end());
        } else {
            bytes.insert(bytes.end(), field.begin(), field.end());
        }
    }
    bytes.push_back('\n');
}

MemoryMap::MemoryMap(const UserPreferenceListPtr& prefList, const DataFrameMetadataPtr& meta) : _preferences(prefList), _metadata(meta) {
}

MemoryMap::~MemoryMap() {
    unmapAndClose();
}

bool MemoryMap::isDirty() const {
    return _isDirty;
}

/**
 *
 * @param colIdx
 * @return empty string if colIdx is out of bounds, for now
 */
const std::string& MemoryMap::columnName(size64 colIdx) const {
    if (colIdx < _columns.size()) return _columns[colIdx];
    return EMPTY_STRING;
}

const std::vector<std::string>& MemoryMap::columnNames() const {
    return _columns;
}

std::shared_ptr<const std::atomic<bool>> MemoryMap::validityToken() const {
    std::lock_guard<std::mutex> lock(_validityMutex);
    return _validity;
}

// Marks every view/Row read from the current buffer as stale, then rolls over to a fresh
// token for whatever gets mapped next - a Row created before this call keeps the old
// (now-false) token forever, while any Row created after a subsequent successful remap gets
// the new one and is trusted again.
void MemoryMap::invalidateViews() {
    std::lock_guard<std::mutex> lock(_validityMutex);
    _validity->store(false, std::memory_order_release);
    _validity = std::make_shared<std::atomic<bool>>(true);
}

void MemoryMap::unmapAndClose() {
    invalidateViews();
    QFileDevice* device = _tempFile ? static_cast<QFileDevice*>(_tempFile.get()) : static_cast<QFileDevice*>(_file.get());
    if (_map && device) {
        device->unmap(_map);
        _map = nullptr;
    }
    if (_tempFile) {
        _tempFile->close();
        _tempFile.reset();  // auto-removes the temp file
    }
    if (_file) {
        _file->close();
        _file.reset();
    }
    _rowOffsets.clear();
    _columnOffsetsFlat.clear();
    _rowColumnIndex.clear();
    _columns.clear();
    _maxColumns = 0;
    _size = 0;
}

bool MemoryMap::loadFile(const QString& path, bool hasHeader, const std::atomic<bool>* cancelRequested) {
    unmapAndClose();

    _originalPath = path;
    _metadata->setHeader(hasHeader);
    _isDirty = false;

    // in future, support writes and copy-on-write to files, just not yet
    if (!_copyOnWriteEnabled) {
        // no working copy - map the original file directly, read-only
        auto file = std::make_unique<QFile>(path);
        if (!file->open(QIODevice::ReadOnly)) {
            logger->error("loadFile: cannot open '{}'", path.toStdString());
            return false;
        }
        _file = std::move(file);
        logger->debug("loadFile: mapped '{}' directly ({} bytes)", _file->fileName().toStdString(), _file->size());
    }

    return remapFile(cancelRequested);
}

// Maps the open file (temp copy if copy-on-write is enabled, otherwise the original file
// directly) into memory and rebuilds indexes. The file must already be open before calling this.
bool MemoryMap::remapFile(const std::atomic<bool>* cancelRequested) {
    // buildIndexes only supports single-character delimiters
    if (_metadata->delimiter().size() != 1) {
        logger->error("remapFile: unsupported delimiter length {} (expected 1)", _metadata->delimiter().size());
        return false;
    }

    QFileDevice* device = _tempFile ? static_cast<QFileDevice*>(_tempFile.get()) : static_cast<QFileDevice*>(_file.get());
    if (!device) {
        logger->error("remapFile: no open file to map");
        return false;
    }

    const qint64 rawSize = device->size();
    if (rawSize < 0) {
        logger->error("remapFile: device->size() returned {} for '{}'", rawSize, device->fileName().toStdString());
        return false;
    }
    _size = static_cast<size64>(rawSize);

    if (_size == 0) {
        // Empty file is valid; indexes stay empty
        buildIndexes(_metadata->hasHeader(), cancelRequested);
        return true;
    }

    _map = device->map(0, static_cast<qint64>(_size));
    if (!_map) {
        logger->error("remapFile: map() failed for '{}'", device->fileName().toStdString());
        return false;
    }

    buildIndexes(_metadata->hasHeader(), cancelRequested);
    return true;
}

/**
 * During the first scan we detect:
 *   newline boundaries  → _rowOffsets
 *   comma boundaries    → _columnOffsetsFlat / _rowColumnIndex
 *
 * Performance (cf. MMapCsvModel):
 *   Approach              Cell access
 *   scan row each time    O(columns)
 *   column index          O(1)
 */
void MemoryMap::buildIndexes(bool hasHeader, const std::atomic<bool>* cancelRequested) {
    _rowOffsets.clear();
    _columnOffsetsFlat.clear();
    _rowColumnIndex.clear();

    std::vector<size64> startCols;
    // single-character delimiter is validated in remapFile()
    const char delim = _metadata->delimiter().front();
    size64 startOffset = 0;

    if (hasHeader) {
        const size64 headerEnd = csv::parseLine({_map, _size}, 0, delim, startCols);
        readColumnNames(startCols, headerEnd);
        startOffset = headerEnd;
        startCols.clear();
    }

    // Push the sentinels: extractCell uses _rowOffsets[row+1] for the row-end boundary and
    // rowColumnOffsets() uses _rowColumnIndex[row+1] for the column-count boundary, so both
    // need one more entry than there are data rows.
    _rowOffsets.push_back(startOffset);
    _rowColumnIndex.push_back(0);

    // Once SAMPLE_ROWS rows have been parsed, extrapolate the average bytes/row and
    // columns/row seen so far across the rest of the file and reserve _rowOffsets,
    // _rowColumnIndex and _columnOffsetsFlat accordingly. Without this, each of those vectors
    // grows geometrically on its own, and on a multi-GB file the later growth steps each
    // memmove the entire array accumulated so far - reserving up front avoids nearly all of
    // that. The estimate is only a heuristic (rows can vary in width); if it undershoots, the
    // vectors just fall back to normal geometric growth for the remainder.
    constexpr size64 SAMPLE_ROWS = 100;
    bool reserved = false;
    size64 rowsSoFar = 0;

    for (size64 i = startOffset; i < _size;) {
        if (rowsSoFar % 50 == 0 && cancelRequested && cancelRequested->load(std::memory_order_relaxed)) {
            logger->debug("buildIndexes: terminated cleanly after {} rows", i);
            return;
        }

        i = csv::parseLine({_map, _size}, i, delim, startCols);

        _maxColumns = (std::max)(_maxColumns, static_cast<size64>(startCols.size()));
        _columnOffsetsFlat.insert(_columnOffsetsFlat.end(), startCols.begin(), startCols.end());
        _rowColumnIndex.push_back(_columnOffsetsFlat.size());
        _rowOffsets.push_back(i);
        ++rowsSoFar;

        if (!reserved && rowsSoFar == SAMPLE_ROWS) {
            const double avgBytesPerRow = static_cast<double>(i - startOffset) / static_cast<double>(rowsSoFar);
            const double avgColumnsPerRow = static_cast<double>(_columnOffsetsFlat.size()) / static_cast<double>(rowsSoFar);
            if (avgBytesPerRow > 0.0) {
                const auto estimatedRows = static_cast<size64>(static_cast<double>(_size - startOffset) / avgBytesPerRow) + 1;
                _rowOffsets.reserve(estimatedRows + 1);
                _rowColumnIndex.reserve(estimatedRows + 1);
                _columnOffsetsFlat.reserve(static_cast<size64>(static_cast<double>(estimatedRows) * avgColumnsPerRow) + 1);
            }
            reserved = true;
        }

        startCols.clear();
    }
}

// Strips a row's trailing line terminator - "\n", "\r", or "\r\n" (parseLine()/consumeNewline()
// in FastParser.cpp accept all three) - so a CRLF-terminated file doesn't leave a dangling '\r'
// on the last column's value. `rowEndWithTerminator` is only guaranteed to have a terminator
// before it for interior rows; the file's very last row has no trailing newline whenever the
// file itself doesn't end in one (very common), so this must check for one rather than assume
// it - otherwise the last byte of the last cell in such a file is silently stripped.
size64 MemoryMap::lastColumnEnd(size64 rowEndWithTerminator) const {
    if (rowEndWithTerminator >= 2 && _map[rowEndWithTerminator - 2] == '\r' && _map[rowEndWithTerminator - 1] == '\n') {
        return rowEndWithTerminator - 2;
    }
    if (rowEndWithTerminator >= 1 && (_map[rowEndWithTerminator - 1] == '\n' || _map[rowEndWithTerminator - 1] == '\r')) {
        return rowEndWithTerminator - 1;
    }
    return rowEndWithTerminator;
}

// Non-owning view of row rowIdx's column start offsets into _columnOffsetsFlat.
std::span<const size64> MemoryMap::rowColumnOffsets(size64 rowIdx) const {
    const size64 begin = _rowColumnIndex[rowIdx];
    const size64 end = _rowColumnIndex[rowIdx + 1];
    return std::span(_columnOffsetsFlat.data() + begin, end - begin);
}

// Reads column names directly from _map using raw byte offsets from parseLine.
// Cannot use extractCell here because _columnOffsetsFlat/_rowColumnIndex are not yet populated.
void MemoryMap::readColumnNames(const std::vector<size64>& cols, size64 lineEnd) {
    _columns.clear();
    for (size64 c = 0; c < cols.size(); ++c) {
        size64 start = cols[c];
        // Non-last field: end just before the delimiter.
        // Last field:     end before the line terminator, if any - a header-only file need not end
        //                 in a newline (lastColumnEnd checks rather than assumes one).
        size64 end = (c + 1 < cols.size()) ? cols[c + 1] - 1 : lastColumnEnd(lineEnd);
        // an empty last field ("a,") ends at or before its own start; never let end - start underflow
        end = (std::max)(end, start);

        // Trim first - handles surrounding whitespace, and a CRLF file's trailing '\r' on the
        // last column, which would otherwise sit between a closing quote and the field's end
        // and defeat the matching leading/trailing quote check below.
        std::string trimmedName = QString::fromUtf8(reinterpret_cast<const char*>(_map + start), static_cast<qsizetype>(end - start)).trimmed().toStdString();

        // Only strip a genuinely matching leading/trailing double-quote pair - the same rule
        // DataFrame::at() applies to cell values - rather than removing every '"' anywhere in
        // the name (which would corrupt a header with a legitimate embedded, non-wrapping
        // quote). Unlike cell values, a single quote is not treated as a quote character here:
        // it is not a valid CSV quote character per RFC 4180, so an embedded ' in a header
        // name is left untouched.
        _columns.emplace_back(strutil::stripMatchingQuotes(trimmedName, "\""));
    }
    logger->trace("readColumnNames: {} columns from '{}'", _columns.size(), _originalPath.toStdString());
}

size64 MemoryMap::rowCount() const {
    return _rowColumnIndex.empty() ? 0 : _rowColumnIndex.size() - 1;
}

size64 MemoryMap::columnCount() const {
    // if we have data rows _maxColumns is non-zero
    if (_maxColumns > 0) return _maxColumns;

    //empty file with no data
    return _columns.size();
}

// Cell access requires no delimiter scanning — O(1).
std::string_view MemoryMap::cellRange(size64 colIdx, size64 rowIdx) const {
    if (rowIdx >= rowCount()) return std::string_view();

    std::span<const size64> cols = rowColumnOffsets(rowIdx);

    if (colIdx >= cols.size()) return std::string_view();

    const size64 start = cols[colIdx];

    size64 end;
    if (colIdx + 1 < cols.size()) {
        end = cols[colIdx + 1] - 1;  // byte just before the next field's delimiter
    } else {
        end = (rowIdx + 1 < _rowOffsets.size()) ? lastColumnEnd(_rowOffsets[rowIdx + 1]) : _size;
    }

    // return - quotes and all
    return std::string_view(reinterpret_cast<const char*>(_map + start), end - start);
}

QString MemoryMap::at2(size64 colIdx, size64 rowIdx) const {
    const std::string_view cell = cellRange(colIdx, rowIdx);
    return QString::fromUtf8(cell.data(), static_cast<qsizetype>(cell.size()));
}

std::string_view MemoryMap::at(size64 colIdx, size64 rowIdx) const {
    return cellRange(colIdx, rowIdx);
}

/**
 * Sample some column values to get an estimate of the column width
 */
size32 MemoryMap::estimateColumnWidth(size64 col) const {
    const size64 numRows = rowCount();
    if (numRows == 0 || col >= rowColumnOffsets(0).size()) return 0;

    // sample ~20 rows spread across file
    constexpr size64 sampleSize = 20;
    const size64 step = (std::max)(static_cast<size64>(1), static_cast<size64>(numRows) / sampleSize);
    size64 maxLen = 0;
    size64 sampled = 0;

    for (size64 row = 0; row < numRows; row += step) {
        maxLen = (std::max)(maxLen, static_cast<size64>(at(col, row).size()));
        if (++sampled >= sampleSize) break;
    }
    return static_cast<size32>(maxLen);
}

// false if not successful
// asume row is empty
bool MemoryMap::row(std::vector<std::string_view>& row, size64 rowIdx) const {
    row.clear();

    if (rowCount() == 0) return false;  // empty DF

    if (rowIdx >= rowCount()) return false;

    std::span<const size64> colOffsets = rowColumnOffsets(rowIdx);
    row.reserve(colOffsets.size());
    for (size64 colIdx = 0; colIdx < colOffsets.size(); colIdx++) {
        std::string_view val = cellRange(colIdx, rowIdx);
        row.push_back(val);
    }
    return true;
}

/**
 *
 * @param row ideally should be empty
 * @param rowIdx
 * @return false if not successful
 */
bool MemoryMap::row(const RowPtr& row, size64 rowIdx) const {
    row->clear();

    if (rowIdx >= rowCount()) return false;

    // So the row can detect later that it's gone stale - see Row::isValid().
    row->setValidityToken(validityToken());

    std::span<const size64> colOffsets = rowColumnOffsets(rowIdx);
    for (size64 colIdx = 0; colIdx < colOffsets.size(); colIdx++) {
        std::string_view val = cellRange(colIdx, rowIdx);
        row->appendAtom(val);
    }
    return true;
}

// -- Structural rewrite helper ------

// Replaces the entire temp-file content with newContent, then rebuilds indexes.
// newContent must be fully constructed from _map *before* calling this,
// because _map is invalidated on the first line of this function.
bool MemoryMap::rewriteFromBuffer(const QByteArray& newContent) {
    return rewriteFromData(newContent.constData(), static_cast<qint64>(newContent.size()));
}

bool MemoryMap::rewriteFromBufferStd(const std::vector<char>& newContent) {
    return rewriteFromData(newContent.data(), static_cast<qint64>(newContent.size()));
}

bool MemoryMap::rewriteFromData(const char* data, qint64 size) {
    if (_tempFile == nullptr || !_tempFile->exists() || !_tempFile->isOpen()) return false;

    invalidateViews();
    // Unmap before resizing (resizing a mapped file is undefined behaviour)
    if (_map) {
        _tempFile->unmap(_map);
        _map = nullptr;
    }

    _tempFile->seek(0);
    _tempFile->resize(0);

    if (_tempFile->write(data, size) != size) {
        logger->error("rewriteFromData: write failed");
        return false;
    }
    _tempFile->flush();

    _rowOffsets.clear();
    _columnOffsetsFlat.clear();
    _rowColumnIndex.clear();
    _columns.clear();
    _maxColumns = 0;

    return remapFile();
}

}  // namespace dtp
