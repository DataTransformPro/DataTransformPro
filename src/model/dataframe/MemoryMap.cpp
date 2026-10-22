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

// Sparse row index tuning - see MemoryMap::_rowCheckpoints and chooseRowStride().
// Finding a row parses forward from its checkpoint across up to (_rowStride - 1) rows, so the
// stride is sized to keep that skip within ROW_SCAN_BYTE_BUDGET bytes: short-row files (where a
// dense index costs the most relative to file size) get a sparse index, wide-row files get
// every row indexed.
static constexpr double ROW_SCAN_BYTE_BUDGET = 512.0;
static constexpr size32 MAX_ROW_STRIDE = 16;

// Source of MemoryMap::_indexGeneration - starts at 1 so 0 can mean "no index".
static std::atomic<size64> nextIndexGeneration{1};

static size32 chooseRowStride(double avgBytesPerRow) {
    if (avgBytesPerRow <= 0.0) return 1;
    const double stride = ROW_SCAN_BYTE_BUDGET / avgBytesPerRow;
    if (stride >= MAX_ROW_STRIDE) return MAX_ROW_STRIDE;
    if (stride <= 1.0) return 1;
    return static_cast<size32>(stride);
}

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
    std::lock_guard lock(_validityMutex);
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
    clearIndexes();
    _size = 0;
}

// Drops the row index so no at()/row() call parses through a stale or unmapped _map.
void MemoryMap::clearIndexes() {
    _indexGeneration = 0;
    _rowCheckpoints.clear();
    _rowStride = 1;
    _rowCount = 0;
    _columns.clear();
    _maxColumns = 0;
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
// Returns false on failure or cancellation; either way the map is unmapped and closed, so a false
// return always leaves it empty.
bool MemoryMap::remapFile(const std::atomic<bool>* cancelRequested) {
    // buildIndexes only supports single-character delimiters
    if (_metadata->delimiter().size() != 1) {
        logger->error("remapFile: unsupported delimiter length {} (expected 1)", _metadata->delimiter().size());
        unmapAndClose();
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
        unmapAndClose();
        return false;
    }
    _size = static_cast<size64>(rawSize);

    if (_size == 0) {
        // Empty file is valid; indexes stay empty
        if (buildIndexes(_metadata->hasHeader(), cancelRequested)) return true;
        unmapAndClose();
        return false;
    }

    _map = device->map(0, static_cast<qint64>(_size));
    if (!_map) {
        logger->error("remapFile: map() failed for '{}'", device->fileName().toStdString());
        unmapAndClose();
        return false;
    }

    if (!buildIndexes(_metadata->hasHeader(), cancelRequested)) {
        unmapAndClose();
        return false;
    }
    return true;
}

/**
 * Single scan over the file recording a sparse row index (_rowCheckpoints, one entry per
 * _rowStride rows), the row count and the widest row (_maxColumns). Column boundaries are
 * deliberately not indexed: a per-cell index costs 8 bytes per field, which for short fields can
 * exceed the file size. Cell access instead parses forward from the row's checkpoint via
 * locateRow(). Returns false if cancelled, leaving the index cleared.
 */
bool MemoryMap::buildIndexes(bool hasHeader, const std::atomic<bool>* cancelRequested) {
    _indexGeneration = nextIndexGeneration.fetch_add(1, std::memory_order_relaxed);
    _rowCheckpoints.clear();
    _rowStride = 1;
    _rowCount = 0;

    std::vector<size64> startCols;
    // single-character delimiter is validated in remapFile()
    const char delim = _metadata->delimiter().front();
    size64 startOffset = 0;

    if (hasHeader) {
        const size64 headerEnd = csv::parseLine({_map, _size}, 0, delim, startCols);
        readColumnNames(startCols, headerEnd);
        startOffset = headerEnd;
        startCols.clear();
    } else {
        // names are generated once the widest row is known
        _columns.clear();
    }

    // Every row is checkpointed (_rowStride == 1) until SAMPLE_ROWS rows have been parsed.
    // Then the average bytes/row seen so far picks the stride, the sampled checkpoints are
    // thinned to match, and the remaining checkpoints are extrapolated across the rest of the
    // file and reserved. Without the reserve the vector grows geometrically on its own, and on
    // a multi-GB file the later growth steps each memmove the entire array accumulated so far.
    // The estimate is only a heuristic (rows can vary in width); if it undershoots, the vector
    // just falls back to normal geometric growth. Files shorter than SAMPLE_ROWS keep stride 1.
    constexpr size64 SAMPLE_ROWS = 100;
    bool sampled = false;

    for (size64 i = startOffset; i < _size;) {
        if (_rowCount % 50 == 0 && cancelRequested && cancelRequested->load(std::memory_order_relaxed)) {
            logger->debug("buildIndexes: terminated cleanly after {} rows", _rowCount);
            clearIndexes();
            return false;
        }

        // checkpoint k always holds the start of row k * _rowStride
        if (_rowCount % _rowStride == 0) _rowCheckpoints.push_back(i);

        i = csv::parseLine({_map, _size}, i, delim, startCols);

        _maxColumns = (std::max)(_maxColumns, static_cast<size64>(startCols.size()));
        ++_rowCount;

        if (!sampled && _rowCount == SAMPLE_ROWS) {
            const double avgBytesPerRow = static_cast<double>(i - startOffset) / static_cast<double>(_rowCount);
            _rowStride = chooseRowStride(avgBytesPerRow);

            // keep only the sampled checkpoints that land on a multiple of the new stride
            size64 kept = 0;
            for (size64 k = 0; k < _rowCheckpoints.size(); k += _rowStride) _rowCheckpoints[kept++] = _rowCheckpoints[k];
            _rowCheckpoints.resize(kept);

            if (avgBytesPerRow > 0.0) {
                const auto estimatedRows = static_cast<size64>(static_cast<double>(_size - startOffset) / avgBytesPerRow) + 1;
                _rowCheckpoints.reserve(estimatedRows / _rowStride + 1);
            }
            logger->debug("buildIndexes: {:.1f} bytes/row sampled, row stride {}", avgBytesPerRow, _rowStride);
            sampled = true;
        }

        startCols.clear();
    }

    // no header - name columns "Column 1".."Column N" so consumers (filter table, stats, reports) have names
    if (!hasHeader) {
        _columns.reserve(_maxColumns);
        for (size64 c = 1; c <= _maxColumns; ++c) _columns.push_back("Column " + std::to_string(c));
    }
    return true;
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

// Starts from whichever known row start is nearest before rowIdx - the cursor's row end or
// the row's checkpoint - skips forward to rowIdx, then parses the row itself. Skipped rows must
// be parsed with parseLine() rather than by scanning for '\n', since a quoted field may contain
// a newline. thread_local so concurrent readers (UI + worker threads) each have their own cursor.
const MemoryMap::RowCursor& MemoryMap::locateRow(size64 rowIdx) const {
    thread_local RowCursor cursor;

    const bool sameIndex = _indexGeneration != 0 && cursor.generation == _indexGeneration;
    if (sameIndex && cursor.rowIdx == rowIdx) return cursor;

    size64 pos = _rowCheckpoints[rowIdx / _rowStride];
    size64 skip = rowIdx % _rowStride;
    if (sameIndex && cursor.rowIdx < rowIdx && rowIdx - cursor.rowIdx - 1 < skip) {
        pos = cursor.rowEnd;
        skip = rowIdx - cursor.rowIdx - 1;
    }

    cursor.generation = 0;  // empty until fully repositioned
    const char delim = _metadata->delimiter().front();
    const std::span<const unsigned char> map(_map, _size);
    for (; skip > 0; --skip) pos = csv::parseLine(map, pos, delim, cursor.cols);
    cursor.rowEnd = csv::parseLine(map, pos, delim, cursor.cols);
    cursor.rowIdx = rowIdx;
    cursor.generation = _indexGeneration;
    return cursor;
}

// Reads column names directly from _map using raw byte offsets from parseLine. Doesn't use
// cellRange() because a header needs its end clamped (an empty last field must not underflow)
// and is trimmed/unquoted, which cell values are not.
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
    return _rowCount;
}

size32 MemoryMap::rowStride() const {
    return _rowStride;
}

size64 MemoryMap::columnCount() const {
    // if we have data rows _maxColumns is non-zero
    if (_maxColumns > 0) return _maxColumns;

    // empty file with no data
    return _columns.size();
}

std::string_view MemoryMap::cellRange(std::span<const size64> cols, size64 colIdx, size64 rowEnd) const {
    if (colIdx >= cols.size()) return std::string_view();

    const size64 start = cols[colIdx];

    size64 end;
    if (colIdx + 1 < cols.size()) {
        end = cols[colIdx + 1] - 1;  // byte just before the next field's delimiter
    } else {
        end = lastColumnEnd(rowEnd);
    }

    // return - quotes and all
    return std::string_view(reinterpret_cast<const char*>(_map + start), end - start);
}

QString MemoryMap::atQString(size64 colIdx, size64 rowIdx) const {
    const std::string_view cell = at(colIdx, rowIdx);
    return QString::fromUtf8(cell.data(), static_cast<qsizetype>(cell.size()));
}

// Locates the row via the thread's cursor (see locateRow()) - repeat calls on the same row
// don't re-parse it.
std::string_view MemoryMap::at(size64 colIdx, size64 rowIdx) const {
    if (rowIdx >= rowCount()) return std::string_view();

    const RowCursor& cursor = locateRow(rowIdx);
    return cellRange(cursor.cols, colIdx, cursor.rowEnd);
}

/**
 * Sample some column values to get an estimate of the column width
 */
size32 MemoryMap::estimateColumnWidth(size64 col) const {
    const size64 numRows = rowCount();
    if (numRows == 0) return 0;
    if (col >= locateRow(0).cols.size()) return 0;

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

    const RowCursor& cursor = locateRow(rowIdx);
    const std::vector<size64>& colOffsets = cursor.cols;
    row.reserve(colOffsets.size());
    for (size64 colIdx = 0; colIdx < colOffsets.size(); colIdx++) {
        std::string_view val = cellRange(colOffsets, colIdx, cursor.rowEnd);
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

    const RowCursor& cursor = locateRow(rowIdx);
    const std::vector<size64>& colOffsets = cursor.cols;
    for (size64 colIdx = 0; colIdx < colOffsets.size(); colIdx++) {
        std::string_view val = cellRange(colOffsets, colIdx, cursor.rowEnd);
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

    // _map is gone - drop the index now so a failure below can't leave at()/row() parsing
    // through a null map
    clearIndexes();
    _size = 0;

    if (!_tempFile->seek(0) || !_tempFile->resize(0)) {
        logger->error("rewriteFromData: cannot truncate temp file: {}", _tempFile->errorString().toStdString());
        return false;
    }
    if (_tempFile->write(data, size) != size) {
        logger->error("rewriteFromData: write failed: {}", _tempFile->errorString().toStdString());
        return false;
    }
    if (!_tempFile->flush()) {
        logger->error("rewriteFromData: flush failed: {}", _tempFile->errorString().toStdString());
        return false;
    }

    return remapFile();
}

}  // namespace dtp
