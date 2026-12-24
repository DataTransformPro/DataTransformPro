#ifndef DTP_CSVWRITER_H
#define DTP_CSVWRITER_H
#include "core/Global.h"

#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <string_view>

namespace dtp {

/**
 * Appends rows to a comma-delimited CSV file, one row at a time, so no rows are kept in memory.
 *
 * A DataFrame already loaded from the file does not see the new rows: call close(), then DataFrame::load().
 * Windows: a loaded DataFrame still has the file open and mapped while the writer adds rows. This can cause problems
 * on Windows. It is safer to load the DataFrame only once, after all rows are written.
 * Not thread safe.
 */
class CsvWriter {
    std::filesystem::path _path;
    std::ofstream _out;
    size64 _rowsWritten = 0;

   public:
    // creates the file if it does not exist, otherwise adds to its end. The directory must exist
    // throws AppException if the file cannot be opened
    explicit CsvWriter(const std::filesystem::path& path);

    // closes the file, but cannot report a failure: call close() to detect one
    ~CsvWriter() = default;

    // Quotes a field if necessary (RFC 4180). A field which is already a valid quoted field is written as-is,
    // because a raw DataFrame cell keeps its quotes. A row with no fields is ignored.
    // throws AppException if the write fails or the writer is closed
    void writeRow(std::span<const std::string> fields);

    void writeRow(std::span<const std::string_view> fields);

    // writes all buffered rows to the file. Does nothing if already closed
    // throws AppException if any row could not be written
    void close();

    // rows written by this writer, including any header
    size64 rowsWritten() const;

    const std::filesystem::path& path() const;

    CsvWriter(const CsvWriter&) = delete;

    CsvWriter(CsvWriter&&) = delete;

    CsvWriter& operator=(const CsvWriter&) = delete;

    CsvWriter& operator=(CsvWriter&&) = delete;

   private:
    void requireOpen() const;

    void writeField(std::string_view field);

    void endRow();
};

}  // namespace dtp

#endif
