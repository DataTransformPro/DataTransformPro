#ifndef DTP_MEMORYMAP_H
#define DTP_MEMORYMAP_H

#include <atomic>
#include <memory>
#include <mutex>

#include <qtypes.h>
#include <span>
#include <string>
#include <vector>
#include <QFile>
#include <QString>
#include <QTemporaryFile>

#include "DataFrameMetadata.h"
#include "core/Global.h"
#include "model/UserPreferenceList.h"
#include "model/dataframe/Row.h"

namespace dtp {

// Serializes a single field value IN PLACE to RFC 4180 CSV: unchanged unless it contains a comma,
// double quote, CR or LF, in which case it is wrapped in quotes with embedded quotes doubled.
void serializeFieldStd(std::string& value);

class MemoryMap {
    // Index - a sparse row index: _rowCheckpoints[k] is the start offset of data row
    // k * _rowStride. Column boundaries are not stored; a row is found by parsing forward
    // from its checkpoint and its columns re-parsed with csv::parseLine() when accessed (see
    // locateRow()). A per-cell index costs 8 bytes per field, which for short fields can
    // exceed the size of the file itself. _rowStride is chosen in buildIndexes() from the sampled
    // average row width so the forward scan stays within ROW_SCAN_BYTE_BUDGET bytes.
    std::vector<size64> _rowCheckpoints;
    size32 _rowStride = 1;
    size64 _rowCount = 0;

    // Process-wide unique id of the current index, assigned by buildIndexes(); 0 = no index.
    // Keys the thread_local RowCursor in locateRow() so a cursor left over from another
    // MemoryMap, or from before a reload, is never mistaken for one into this index.
    size64 _indexGeneration = 0;

    // The last row located on a thread: its columns' start offsets and its end offset.
    // Row-by-row callers (proxy filtering, painting, statistics) read a row's cells one at() at
    // a time and then move to the next row; the cursor makes the repeat at() calls on a row free
    // and lets the next row be parsed straight on from this one's end instead of going back to
    // its checkpoint.
    struct RowCursor {
        size64 generation = 0;  // _indexGeneration this was located under; 0 = empty
        size64 rowIdx = 0;
        size64 rowEnd = 0;  // start of the next row, terminator included
        std::vector<size64> cols;
    };

    std::vector<std::string> _columns;  // header column names ("Column N" if no header)
    size64 _maxColumns = 0;

    // File state
    std::unique_ptr<QTemporaryFile> _tempFile;  // R/W working copy; auto-removed on destruction; only used if _copyOnWriteEnabled
    std::unique_ptr<QFile> _file;               // read-only mapping of the original file; used when _copyOnWriteEnabled is false
    uchar* _map = nullptr;
    size64 _size = 0;

    // Metadata
    QString _originalPath;

    // currently no file updates supported
    bool _copyOnWriteEnabled = false;
    // only used if _copyOnWriteEnabled = true
    bool _isDirty = false;

    UserPreferenceListPtr _preferences;
    DataFrameMetadataPtr _metadata;

    // Goes false exactly when _map is unmapped or rewritten (unmapAndClose()/
    // rewriteFromBuffer*()), invalidating every std::string_view this MemoryMap has handed
    // out. row(RowPtr) attaches the current token to the Row it fills, so a Row held past
    // such an event can detect it's stale instead of silently reading freed memory.
    // _validityMutex guards read (copy-out in validityToken()) vs. write (reassignment in
    // invalidateViews()) of _validity itself - plain shared_ptr copy/assign is not thread-safe.
    mutable std::mutex _validityMutex;
    std::shared_ptr<std::atomic<bool>> _validity = std::make_shared<std::atomic<bool>>(true);

   public:
    MemoryMap(const UserPreferenceListPtr& prefList, const DataFrameMetadataPtr& meta);
    ~MemoryMap();

    // cancelRequested, if non-null, is polled during index building so a load of a large file
    // can be abandoned promptly (cooperative cancellation) instead of running to completion.
    // Returns false on failure or cancellation; after a cancel the map is left empty.
    bool loadFile(const QString& path, bool hasHeader = true, const std::atomic<bool>* cancelRequested = nullptr);

    bool isDirty() const;

    size64 rowCount() const;
    size64 columnCount() const;

    size32 estimateColumnWidth(size64 col) const;

    // Rows per index checkpoint (1 = every row indexed). Exposed for tests/diagnostics.
    size32 rowStride() const;

    const std::string& columnName(size64 colIdx) const;

    const std::vector<std::string>& columnNames() const;

    std::string_view at(size64 colIdx, size64 rowIdx) const;
    // UTF-8-decoded copy of at(), so it stays valid after the map is remapped or closed
    QString atQString(size64 colIdx, size64 rowIdx) const;

    bool row(std::vector<std::string_view>& row, size64 rowIdx) const;
    bool row(const RowPtr& row, size64 rowIdx) const;

    // See _validity above. Exposed so callers who hold string_views/Rows independently of
    // row() (should that ever be needed) can attach the same staleness check.
    std::shared_ptr<const std::atomic<bool>> validityToken() const;

    MemoryMap(const MemoryMap&) = delete;

    MemoryMap(MemoryMap&&) = delete;

    MemoryMap& operator=(const MemoryMap&) = delete;

    MemoryMap& operator=(MemoryMap&&) = delete;

   private:
    // false if cancelled via cancelRequested
    bool buildIndexes(bool hasHeader, const std::atomic<bool>* cancelRequested = nullptr);
    void clearIndexes();
    void readColumnNames(const std::vector<size64>& startCols, size64 lineEnd);

    // Locates row rowIdx and returns this thread's cursor positioned on it. rowIdx must be
    // < rowCount(). The returned reference is only valid until the next locateRow() call on
    // the same thread. Cost: free if already on rowIdx, one row parse if rowIdx follows the
    // cursor, otherwise bounded by roughly ROW_SCAN_BYTE_BUDGET plus the row's own bytes.
    const RowCursor& locateRow(size64 rowIdx) const;

    // Exclusive end-of-content offset for the last column of a row whose next row starts at
    // rowEndWithTerminator (RowCursor::rowEnd) - strips the row's line terminator,
    // which parseLine()/consumeNewline() may be "\n", "\r", or "\r\n" (see FastParser.cpp).
    size64 lastColumnEnd(size64 rowEndWithTerminator) const;

    // Shared cell-boundary arithmetic for at()/atQString()/row(), kept in one place. Cheap - the
    // per-cell cost on the hot path (every visible cell, on every scroll) is locateRow(), which
    // parses the row. `cols` and `rowEnd` must come from the same RowCursor.
    std::string_view cellRange(std::span<const size64> cols, size64 colIdx, size64 rowEnd) const;

    void unmapAndClose();
    void invalidateViews();
    bool remapFile(const std::atomic<bool>* cancelRequested = nullptr);

    // Writes newContent to the temp file and rebuilds the index.
    // newContent must be fully built from _map *before* calling this,
    // because _map is invalidated on the first line of the function.
    bool rewriteFromBuffer(const QByteArray& newContent);
    bool rewriteFromBufferStd(const std::vector<char>& newContent);
    bool rewriteFromData(const char* data, qint64 size);
};

using MemoryMapPtr = std::shared_ptr<MemoryMap>;

}  // namespace dtp

#endif
