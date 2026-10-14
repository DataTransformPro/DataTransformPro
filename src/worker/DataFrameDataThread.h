#ifndef DTP_DATAFRAMETHREAD_H
#define DTP_DATAFRAMETHREAD_H

#include <atomic>
#include <QThread>

#include "model/dataframe/DataFrame.h"
#include <filesystem>
#include "core/Global.h"
#include "model/convert/InputConversion.h"

namespace dtp {

// read entire dataframe and get row and column count
// requires DF object with metadata
class DataFrameDataThread : public QThread {
    Q_OBJECT

    std::atomic<bool> _cancelRequested{false};
    std::atomic<bool> _failed{false};
    DataFramePtr _dataframe = nullptr;
    std::filesystem::path _path;
    size32 _id;
    InputConversionPtr _conversion = nullptr;  // optional - passed in user adding a DF

   public:
    DataFrameDataThread(const std::filesystem::path& path, const InputConversionPtr& conversion);

    ~DataFrameDataThread() override;

    void setDataFrame(const DataFramePtr& df);

    // Cooperative cancellation: polled by DataFrame::load() -> MemoryMap::buildIndexes() during
    // run(). Safe to call from another thread (e.g. from the destructor while run() is still
    // executing) - QThread::terminate() is not used here as it can stop run() mid-MemoryMap-load
    // with no guarantee the file mapping is released cleanly.
    void requestCancel();

    // Requests cancellation and blocks until run() returns (no-op if not running). Called by the
    // destructor and by owners that must not outlive the load (e.g. DataFrameLoader).
    void shutdown();

    // True once run() has caught an exception from _dataframe->load() - complete() is never
    // emitted in that case, so callers waiting on this thread must check this rather than
    // assuming a finished thread means a successfully loaded dataframe.
    bool failed() const;

    size32 rows() const;

    size32 columns() const;

   protected:
    void run() override;

   signals:
    void complete(const DataFramePtr& details);
};

}  // namespace dtp

#endif
