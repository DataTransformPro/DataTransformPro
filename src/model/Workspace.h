#ifndef DTP_WORKSPACE_H
#define DTP_WORKSPACE_H
#include <string_view>
#include <unordered_map>
#include <vector>

#include "FileGroup.h"
#include "ReportCreatedMessage.h"
#include "convert/InputConversion.h"
#include <filesystem>
#include "core/Id.h"
#include "dataframe/DataFrame.h"
#include "dataframe/DataFrameLoader.h"

#include <QTextDocument>

namespace dtp {

// a tab that was open when the workspace was saved
struct WorkspaceTab {
    static constexpr std::string_view DATAFRAME = "dataframe";
    static constexpr std::string_view REPORT = "report";
    static constexpr std::string_view SCRIPT = "script";

    std::string type;  // DATAFRAME, REPORT or SCRIPT
    Id id;             // dataframe, report or script id

    bool operator==(const WorkspaceTab&) const = default;
};

// collect background thread results here and use pubsub to propagate to other UI elements in Qt thread
class Workspace : public ISubscriber {
    Id _id = generateId("w");
    // "2" added the open tabs; a version "1" file has an empty, meaningless "tabs" element
    std::string _version = "2";
    std::string _name = "My Workspace";
    std::unordered_map<Id, DataFramePtr> _dataframes;
    std::unordered_map<Id, FileGroupPtr> _fileGroups;
    std::unordered_map<Id, TextDocumentPtr> _reports;
    std::vector<TextDocumentPtr> _scripts;

    // workspace-level overrides only (persisted in the .wk file); merged over the current global prefs per load
    UserPreferenceListPtr _preferences = std::make_shared<UserPreferenceList>();
    // loader for each file path, keyed by hashPath(). Doubles as the "already loading/loaded" check so the same file is not loaded twice
    std::unordered_map<size64, std::shared_ptr<DataFrameLoader>> _loaders;

    std::string _lastDirectory = "";

    std::vector<WorkspaceTab> _openTabs;
    int _currentTab = -1;  // index into _openTabs
    // false when loaded from a version "1" file, which did not record its open tabs
    bool _openTabsRecorded = false;

   public:
    static constexpr std::string_view FILE_EXTENSION = ".wk";

    Workspace();

    explicit Workspace(const std::string& name);

    Workspace(const Id& id, const std::string& name);

    ~Workspace() override;

    void addDataFrame(const DataFramePtr& df);

    void addFileGroup(const FileGroupPtr& fg);

    void deleteFileGroup(const Id& groupId);

    void addReport(const TextDocumentPtr& report);

    TextDocumentPtr getReport(const Id& id) const;

    // removes the report by document identity; no-op if it is not in the workspace
    void deleteReport(const TextDocumentPtr& report);

    void addScript(const TextDocumentPtr& script);

    // removes the script by document identity; no-op if it is not in the workspace
    void deleteScript(const TextDocumentPtr& script);

    UserPreferenceListPtr effectivePreferences(const UserPreferenceListPtr& globalPrefs) const;

    static std::shared_ptr<Workspace> load(const std::filesystem::path& path, const UserPreferenceListPtr& globalPrefs);

    void loadWorkspaceDataFrame(const nlohmann::json& dfJson, const UserPreferenceListPtr& globalPrefs);

    static DataFrameMetadataPtr loadDataFrameMetadata(const nlohmann::json& dfJson);

    void loadNewDataFrame(const std::filesystem::path& path, const std::vector<ColumnType>& columnTypes, const InputConversionPtr& conversion,
                          const std::string& delim, bool hasHeader, const UserPreferenceListPtr& globalPrefs = nullptr);

    DataFramePtr getDataFrameByName(const std::string& name) const;

    DataFramePtr getDataFrame(const Id& id) const;

    DataFrameLoaderPtr loader(const DataFramePtr& df) const;

    DataFrameVectorPtr allDataFrames() const;

    FileGroupVector allGroups() const;

    std::vector<TextDocumentPtr> allReports() const;

    std::vector<TextDocumentPtr> allScripts() const;

    int groupCount() const;

    int dataFrameCount() const;

    int reportCount() const;

    int scriptCount() const;

    void removeDataFrame(const Id& id);

    void rename(const std::string& newName);

    const Id& id() const;

    const std::string& version() const;

    const std::string& name() const;

    const std::string& lastDirectory() const;

    void updateLastDirectory(const std::string& directory);

    // tabs in tab bar order; currentTab indexes tabs, -1 for none
    void setOpenTabs(const std::vector<WorkspaceTab>& tabs, int currentTab);

    const std::vector<WorkspaceTab>& openTabs() const;

    int currentTab() const;

    bool openTabsRecorded() const;

    std::filesystem::path save(const std::filesystem::path& path);

    static std::unordered_map<std::string, Id> migrateWorkspaceFiles(const std::filesystem::path& dir);

    FileGroupPtr getFileGroup(const Id& id) const;

    UserPreferenceListPtr preferences() const;

    void handleMessage(Message& msg) override;

    Workspace(const Workspace&) = delete;

    Workspace(Workspace&&) = delete;

    Workspace& operator=(const Workspace&) = delete;

    Workspace& operator=(Workspace&&) = delete;

   private:
    void initSubscribers();

    void initiateLoader(const Id& dfId, const DataFrameMetadataPtr& metaData, const std::filesystem::path& path, const UserPreferenceListPtr& globalPrefs,
                        const InputConversionPtr& conversion);

    void eraseFailedLoader(size64 hash);

    static size64 hashPath(const std::filesystem::path& path);
};

using WorkspacePtr = std::shared_ptr<Workspace>;

}  // namespace dtp

#endif
