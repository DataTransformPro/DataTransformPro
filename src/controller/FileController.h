#ifndef DTP_FILECONTROLLER_H
#define DTP_FILECONTROLLER_H
#include <QMainWindow>
#include <QTabWidget>
#include <optional>
#include <unordered_set>
#include <vector>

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
    // tabs of the last loaded workspace, in saved order. Dataframe tabs are only created as each
    // dataframe's load completes, so these are kept to place (and select) the tabs as they arrive.
    std::vector<WorkspaceTab> _restoreTabs;
    int _restoreCurrentTab = -1;  // index into _restoreTabs
    // workspace dataframes whose tab was closed when the workspace was saved
    std::unordered_set<Id> _restoreHiddenDataFrames;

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

    // saved tabs of the last loaded workspace, in tab bar order
    const std::vector<WorkspaceTab>& tabsToRestore() const;

    // moves a restored tab to its saved position, and selects it if it was the current tab
    void placeRestoredTab(QWidget* page) const;

    // selects the saved current tab, if it is open
    void selectRestoredCurrentTab() const;

    const std::shared_ptr<Workspace>& workspace() const;

    // writes the report's html to path, false (and logged) on failure
    static bool writeReport(const TextDocumentPtr& report, const std::filesystem::path& path);

    // writes the script's plain text to path, false (and logged) on failure
    static bool writeScript(const TextDocumentPtr& script, const std::filesystem::path& path);

    // sets the report/script DocumentTitle to the trimmed name and publishes a RenameMessage.
    // false (nothing changed) if the name is empty or the same as the current title
    static bool renameDocument(const TextDocumentPtr& document, const std::string& newName);

    void setConfiguration(const ApplicationConfigurationPtr& config);

    FileController(const FileController&) = delete;

    FileController(FileController&&) = delete;

    FileController& operator=(const FileController&) = delete;

    FileController& operator=(FileController&&) = delete;

   public slots:
    // close its tab, remove it from the tree and delete it from the workspace (and its groups)
    void deleteDataFrame(const Id& id) const;

    void renameWorkspace(const std::string& newName) const;

    // asks for a new name for a report or script, then renames it
    void showRenameDialog(const TextDocumentPtr& document, const std::string& currentName) const;

   private:
    void doLoadNewDataFrame(const std::filesystem::path& path, const InputConversionPtr& conversion, const UserPreferenceListPtr& globalPrefs,
                            const std::vector<ColumnType>& columnTypes, const std::string& delim, bool hasHeader) const;

    void addDataFrameUI(const DataFramePtr& dataframe);

    // workspace tab entry for a tab page, nullopt if the page is not a dataframe/report/script tab
    std::optional<WorkspaceTab> workspaceTab(const QWidget* page) const;

    void clearTabRestore();

    DataFrameTab* addDataFrameTab(const DataFramePtr& dataframe) const;

    void deleteDataFrameUI(const Id& id) const;

    // asks for a file name, then writes the report to it
    void saveReport(const TextDocumentPtr& report) const;

    // closes the report's tab and removes its tree node; the workspace removes its own copy on DeleteReportMessage
    void deleteReport(const TextDocumentPtr& report) const;

    // asks for a file name, then writes the script to it
    void saveScript(const TextDocumentPtr& script) const;

    // closes the script tab; the workspace removes its own copy on DeleteScriptMessage
    void deleteScript(const TextDocumentPtr& script) const;

    // retitles the report/script tabs showing the document
    void renameDocumentTabs(const TextDocumentPtr& document, const std::string& name) const;
};

}  // namespace dtp

#endif
