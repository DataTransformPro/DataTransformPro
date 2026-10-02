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
    // Index - the only per-row state kept: 8 bytes per row, independent of column count.
    // Column boundaries are not stored; a row is re-parsed with csv::parseLine() when
    // accessed (see rowColumnOffsets()). A per-cell index costs 8 bytes per field, which
    // for short fields can exceed the size of the file itself.
    std::vector<size64> _rowOffsets;  // sentinel (first data row start) + one end-of-row offset per data row

    std::vector<std::string> _columns;  // header column names (empty if no header)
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
    bool loadFile(const QString& path, bool hasHeader = true, const std::atomic<bool>* cancelRequested = nullptr);

    bool isDirty() const;

    size64 rowCount() const;
    size64 columnCount() const;

    size32 estimateColumnWidth(size64 col) const;

    const std::string& columnName(size64 colIdx) const;

    const std::vector<std::string>& columnNames() const;

    std::string_view at(size64 colIdx, size64 rowIdx) const;
    QString at2(size64 colIdx, size64 rowIdx) const;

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
    void buildIndexes(bool hasHeader, const std::atomic<bool>* cancelRequested = nullptr);
    void readColumnNames(const std::vector<size64>& startCols, size64 lineEnd);

    // Re-parses row rowIdx and fills `cols` with the absolute byte offset of each column's
    // start. rowIdx must be < rowCount(). Cost is O(row bytes).
    void rowColumnOffsets(size64 rowIdx, std::vector<size64>& cols) const;

    // Exclusive end-of-content offset for the last column of a row whose next row starts at
    // rowEndWithTerminator (i.e. _rowOffsets[rowIdx + 1]) - strips the row's line terminator,
    // which parseLine()/consumeNewline() may be "\n", "\r", or "\r\n" (see FastParser.cpp).
    size64 lastColumnEnd(size64 rowEndWithTerminator) const;

    // Shared cell-boundary arithmetic for at()/at2()/row() - cell access is the hottest
    // code path in the app (every visible cell, on every scroll, in a memory-mapped multi-GB
    // file goes through here), so this exists purely to keep that arithmetic in one place.
    // `cols` must be row rowIdx's offsets from rowColumnOffsets().
    std::string_view cellRange(std::span<const size64> cols, size64 colIdx, size64 rowIdx) const;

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
