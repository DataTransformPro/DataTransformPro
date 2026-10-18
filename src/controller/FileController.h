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

class DataFrameTab;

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

    const UserPreferenceListPtr& applicationPreferences() const;

    void newWorkspace();

    void removeWorkspace();

    void loadWorkspace(const std::filesystem::path& workspacePath, const std::string& workspaceName);

    void initializeUI(WorkspaceTree* t, QTabWidget* tabContainer);

    void handleMessage(Message& msg) override;

    void selectDataFrame(const std::string& df) const;

    // selects the dataframe's tab, recreating it if the user closed it
    void showDataFrame(const std::string& name) const;

    void saveWorkspace() const;

    const std::shared_ptr<Workspace>& workspace() const;

    // writes the report's html to path, false (and logged) on failure
    static bool writeReport(const TextDocumentPtr& report, const std::filesystem::path& path);

    // writes the script's plain text to path, false (and logged) on failure
    static bool writeScript(const TextDocumentPtr& script, const std::filesystem::path& path);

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

    DataFrameTab* addDataFrameTab(const DataFramePtr& dataframe) const;

    void deleteDataFrameUI(const Id& id) const;

    // asks for a file name, then writes the report to it
    void saveReport(const TextDocumentPtr& report) const;

    // closes the report's tab and removes its tree node; the workspace removes its own copy on DeleteReportMessage
    void deleteReport(const TextDocumentPtr& report) const;

    // asks for a file name, then writes the script to it
    void saveScript(const TextDocumentPtr& script) const;

    // the workspace removes its own copy on DeleteScriptMessage
    void deleteScript(const TextDocumentPtr& script) const;
};

}  // namespace dtp

#endif
