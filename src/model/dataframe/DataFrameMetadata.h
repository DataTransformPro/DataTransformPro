#ifndef DTP_DATAFRAMEMETADATA_H
#define DTP_DATAFRAMEMETADATA_H
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include "Category.h"

#include <nlohmann/json.hpp>
#include "Column.h"
#include "ColumnTypeAtomVisitor.h"
#include "model/convert/ColumnConverter.h"
#include "model/convert/InputConversion.h"

namespace dtp {

class DataFrameMetadata {
    // column -> column type
    // column 0 is row id and is kept here, even if not used - TODO later
    std::vector<ColumnType> _columnTypes;
    std::map<size32, ColumnConverterPtr> _columnConverters;
    std::vector<CategoryPtr> _columnCategories;
    std::string _delimiter;  // assume just one for now
    bool _hasHeader = true;
    std::atomic<bool> _ready{false};
    mutable std::mutex _readyMutex;  // guards the _readyChanged wait/notify only
    mutable std::condition_variable _readyChanged;

   public:
    explicit DataFrameMetadata(size32 columns);

    DataFrameMetadata() = default;

    ~DataFrameMetadata() = default;

    ColumnType columnType(size32 col) const;

    void setColumnConverter(size32 col, const ColumnConverterPtr& converter);

    ColumnConverterPtr columnConverter(size32 col) const;

    void setupColumnTypes(const ColumnTypeAtomVisitor& visitor);

    void setColumnType(size32 col, ColumnType type);

    void save(nlohmann::ordered_json& json) const;

    bool columnTypesKnown() const;

    void load(const nlohmann::ordered_json& json);

    void setHeader(bool header);

    void setColumns(size32 columns);

    void setDelimiter(const std::string& delimiter);

    const std::string& delimiter() const;

    bool hasHeader() const;

    // true once DataFrameDataThread has finished writing column types/converters for the
    // current load. A non-null DataFrameMetadataPtr only proves the loader attached a metadata
    // object (up front, before the load thread starts), not that the types are written yet, so
    // readers that need them must wait for this.
    bool isReady() const;

    // called once by DataFrameDataThread::run() after all metadata writes for the load
    // are complete, and before it emits its completion signal.
    void markReady();

    // blocks until markReady() is called or timeout expires; returns isReady(). Lets a worker wait
    // for the load without polling, while still waking periodically to check its own cancel flag.
    bool waitUntilReady(std::chrono::milliseconds timeout) const;

    void setColumnCategory(size32 col, const CategoryPtr& category);

    std::optional<CategoryPtr> columnCategory(size32 col) const;

    size32 columns() const;

    size32 columnConverters() const;

    void addMetadataConverters(const InputConversionPtr& conversion);

    DataFrameMetadata(const DataFrameMetadata&) = delete;

    DataFrameMetadata(DataFrameMetadata&&) = delete;

    DataFrameMetadata& operator=(const DataFrameMetadata&) = delete;

    DataFrameMetadata& operator=(DataFrameMetadata&&) = delete;

   private:
    std::string_view encodeDelimiter() const;
    static std::string_view decodeDelimiter(std::string_view encodedDelim);
};

using DataFrameMetadataPtr = std::shared_ptr<DataFrameMetadata>;

}  // namespace dtp

#endif
