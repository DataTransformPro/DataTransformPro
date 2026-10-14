#ifndef DTP_DATAFRAME_H
#define DTP_DATAFRAME_H
#include <atomic>

#include "DataFrameMetadata.h"
#include "Row.h"
#include <filesystem>
#include "core/Id.h"
#include "model/UserPreferenceList.h"
#include "MemoryMap.h"
#include "core/ISubscriber.h"

namespace dtp {

class DataFrame;

using DataFramePtr = std::shared_ptr<DataFrame>;
using DataFrameVector = std::vector<DataFramePtr>;
using DataFrameVectorPtr = std::shared_ptr<std::vector<DataFramePtr>>;

/**
 * Tabular data which may or may not be fully loaded so accessing
 * row N may not actually be the Nth row in data. Large datasets
 * will be loaded piecemeal. DataLoader know which blocks have been loaded
 *
 * Uses Memory Map for all access - nothing is loaded into memory
 */
class DataFrame : public ISubscriber {
    Id _id;
    std::filesystem::path _path;  // source CSV file; empty for in-memory data frames
    std::string _niceName;        // file name without extension
    bool _hasRowId;
    DataFrameMetadataPtr _metadata = nullptr;
    UserPreferenceListPtr _preferences = nullptr;
    MemoryMapPtr _map = nullptr;
    std::atomic<bool> _showQuotes = false;

   public:
    DataFrame(const std::string& name, UserPreferenceListPtr preferences);

    DataFrame(const char* name, const UserPreferenceListPtr& preferences);

    DataFrame(const Id& id, const std::filesystem::path& path, UserPreferenceListPtr preferences);

    DataFrame(const std::filesystem::path& path, UserPreferenceListPtr preferences);

    DataFrame(const std::filesystem::path& path, const std::string& name, bool rowId, UserPreferenceListPtr preferences);

    ~DataFrame() override;

    // cancelRequested, if non-null, is polled while indexing the file so a load of a large
    // file can be abandoned promptly (cooperative cancellation) rather than run to completion.
    void load(const std::atomic<bool>* cancelRequested = nullptr);

    static void setHeader(const std::vector<std::string>& hdr);

    const std::string& columnName(size64 col) const;

    const std::vector<std::string>& columnNames() const;

    void addRow(const RowPtr& row) const;

    bool row(size64 rowIdx, std::vector<std::string_view>& rows) const;

    bool row(size64 rowIdx, const RowPtr& rows) const;

    void setMetadata(const DataFrameMetadataPtr& meta);

    DataFrameMetadataPtr metadata() const;

    // may be null
    const UserPreferenceListPtr& preferences() const;

    std::string_view operator()(size64 col, size64 row) const;

    std::string_view at(size64 col, size64 row) const;

    size64 insertBlock(size64 rowIndex, const std::vector<RowPtr>& block) const;

    size64 rowCount() const;

    size64 columnCount() const;

    size32 estimateColumnWidth(size64 col) const;

    void removeRows(size64 start, size64 count) const;

    const std::string& name() const;

    std::string file() const;

    const std::filesystem::path& filePath() const;

    const Id& id() const;

    void handleMessage(Message& msg) override;

    DataFrame(const DataFrame&) = delete;

    DataFrame(DataFrame&&) = delete;

    DataFrame& operator=(const DataFrame&) = delete;

    DataFrame& operator=(DataFrame&&) = delete;

   private:
    void init(bool hasRowId);

    void initProcessingFlags();

    void initSubcriptions();

    // only for filters to do this
    void setMemoryMap(MemoryMapPtr map);
};

}  // namespace dtp

#endif
