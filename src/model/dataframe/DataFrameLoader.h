#ifndef DTP_DATAFRAMELOADER_H
#define DTP_DATAFRAMELOADER_H
#include <QtCore/QObject>

#include "DataFrame.h"
#include "worker/DataFrameDataThread.h"
#include <filesystem>
#include "core/Global.h"
#include "model/convert/InputConversion.h"

namespace dtp {

struct RowStats {
    size32 rows = 0;
    size32 rowBytes = 0;
};

class DataFrameLoader : public QObject {
    Q_OBJECT

    std::filesystem::path _path;
    std::vector<std::string> _header;
    DataFramePtr _dataFrame = nullptr;
    RowStats _rowStats;
    std::atomic<bool> _hasCompleted{false};
    // contains real rowcount, not all of which may be loaded
    std::shared_ptr<DataFrameDataThread> _dataFrameDataThread;
    InputConversionPtr _conversion = nullptr;  // optional - passed in user adding a DF
    DataFrameMetadataPtr _metadata;            // mandatory - created by caller
    UserPreferenceListPtr _preferences;

   public:
    DataFrameLoader(const std::filesystem::path& path, const DataFrameMetadataPtr& meta, const UserPreferenceListPtr& prefs,
                    const InputConversionPtr& conversion);

    ~DataFrameLoader() override;

    void spawn(const Id& id);

    const std::shared_ptr<DataFrameDataThread>& dataThread() const;

    DataFramePtr dataFrame() const;

    bool hasCompleted() const;
    void setCompleted();

    // Only meaningful once hasCompleted() is true - see DataFrameDataThread::failed().
    bool loadFailed() const;

   public slots:
    void dataFrameThreadFinished(const DataFramePtr& details);

   public:
    DataFrameLoader(const DataFrameLoader&) = delete;

    DataFrameLoader(DataFrameLoader&&) = delete;

    DataFrameLoader& operator=(const DataFrameLoader&) = delete;

    DataFrameLoader& operator=(DataFrameLoader&&) = delete;
};

using DataFrameLoaderPtr = std::shared_ptr<DataFrameLoader>;

}  // namespace dtp

#endif
