#ifndef DTP_FILECONTROLLER_H
#define DTP_FILECONTROLLER_H
#include <QMainWindow>
#include <QTabWidget>

#include "DelimiterAnalyzer.h"
#include "core/ISubscriber.h"
#include "model/ApplicationConfiguration.h"
#include "model/Workspace.h"
#include "model/convert/InputConversion.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/tree/WorkspaceTree.h"

namespace dtp {

class FileController : public QObject, public ISubscriber {
    Q_OBJECT
    QMainWindow* _parent;
    WorkspaceTree* _tree;
    QTabWidget* _tab;
    std::shared_ptr<Workspace> _workspace;
    UserPreferenceListPtr _applicationPreferences;
    ApplicationConfigurationPtr _config;

   public:
    explicit FileController(QMainWindow* window = nullptr);

    ~FileController() override;

    void loadNewDataFrame(const UserPreferenceListPtr& globalPrefs) const;

    void setApplicationPreferences(const UserPreferenceListPtr& prefs);

    void newWorkspace();

    void removeWorkspace();

    void loadWorkspace(const std::filesystem::path& workspacePath, const std::string& workspaceName);

    void initializeUI(WorkspaceTree* t, QTabWidget* tabContainer);

    void handleMessage(Message* msg) override;

    void selectDataFrame(const std::string& df) const;

    void saveWorkspace() const;

    const std::shared_ptr<Workspace>& workspace() const;

    void setConfiguration(const ApplicationConfigurationPtr& config);

    FileController(const FileController&) = delete;

    FileController(FileController&&) = delete;

    FileController& operator=(const FileController&) = delete;

    FileController& operator=(FileController&&) = delete;

   public slots:
    // close its tab, remove it from the tree and delete it from the workspace (and its groups)
    void deleteDataFrame(const Id& id) const;

    void renameWorkspace(const std::string& newName) const;

   private:
    void doLoadNewDataFrame(const std::filesystem::path& path, const InputConversionPtr& conversion, const UserPreferenceListPtr& globalPrefs,
                            const std::vector<ColumnType>& columnTypes, const std::string& delim) const;

    void addDataFrameUI(const DataFramePtr& dataframe) const;

    void deleteDataFrameUI(const Id& id) const;
};

}  // namespace dtp

#endif
