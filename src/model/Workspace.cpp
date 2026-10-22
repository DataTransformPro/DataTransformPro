#include "Workspace.h"

#include <algorithm>
#include <fstream>
#include <spdlog/sinks/basic_file_sink.h>

#include <nlohmann/json.hpp>
#include "core/Format.h"
#include "core/PubSub.h"
#include "dataframe/DataFrameLoader.h"
#include "dataframe/DataFrameMessage.h"
#include "ReportMessage.h"
#include "Script.h"
#include "ScriptMessage.h"
#include "LoadException.h"
#include "SaveException.h"
#include "convert/InputConversion.h"
#include "math/Hash.h"
#include "io/Directory.h"

namespace dtp {

constexpr std::string_view WORKSPACE_ID = "id";
constexpr std::string_view WORKSPACE_VERSION = "version";
constexpr std::string_view WORKSPACE_NAME = "workspace";
constexpr std::string_view DATAFRAMES = "dataframes";
constexpr std::string_view GROUPS = "groups";
constexpr std::string_view TABS = "tabs";
constexpr std::string_view CURRENT_TAB = "currentTab";
constexpr std::string_view TAB_TYPE = "type";
constexpr std::string_view TAB_ID = "id";
constexpr std::string_view FIRST_VERSION = "1";
constexpr std::string_view REPORTS = "reports";
constexpr std::string_view SCRIPTS = "scripts";
constexpr std::string_view TRANSFORMS = "transforms";
constexpr std::string_view LAST_DIR = "lastDir";
constexpr std::string_view PREFERENCES = "preferences";

static auto logger = spdlog::basic_logger_mt("Workspace", LOG_FILE());

constexpr std::string_view DATAFRAME_ID = "id";
constexpr std::string_view DATAFRAME_PATH = "dataframe";
constexpr std::string_view DATAFRAME_META = "metadata";

Workspace::Workspace() {
    initSubscribers();
}

Workspace::Workspace(const std::string& name) : _name(name) {
    initSubscribers();
}

Workspace::Workspace(const Id& id, const std::string& name) : _id(id), _name(name) {
    initSubscribers();
}

// Cooperatively cancels and waits for a loader's in-flight thread, so it cannot outlive the
// dataframe/workspace state it is loading into. Safe if the thread is not running.
static void stopLoader(const std::shared_ptr<DataFrameLoader>& dfl) {
    if (dfl == nullptr) return;
    const auto& thread = dfl->dataThread();
    if (thread == nullptr || !thread->isRunning()) return;
    thread->requestCancel();
    thread->wait();
}

Workspace::~Workspace() {
    PubSub::instance()->unsubscribeAll(this);
    // stop loader threads before releasing the dataframes they are populating
    for (const auto& dfl : _loaders | std::views::values) stopLoader(dfl);
    _loaders.clear();
    _dataframes.clear();  // smart ptrs should clean themselves up
}

void Workspace::initSubscribers() {
    PubSub::instance()->subscribe(DataFrameLoadedMessage::typeID, this);
    PubSub::instance()->subscribe(ReportCreatedMessage::typeID, this);
    PubSub::instance()->subscribe(DeleteReportMessage::typeID, this);
    PubSub::instance()->subscribe(ScriptCreatedMessage::typeID, this);
    PubSub::instance()->subscribe(DeleteScriptMessage::typeID, this);
}

DataFrameVectorPtr Workspace::allDataFrames() const {
    DataFrameVectorPtr values = std::make_shared<DataFrameVector>();
    for (const auto& value : _dataframes | std::views::values) {
        values->push_back(value);
    }
    return values;
}

FileGroupVector Workspace::allGroups() const {
    FileGroupVector values{};
    for (const auto& fg : _fileGroups | std::views::values) {
        values.push_back(fg);
    }
    return values;
}

std::vector<TextDocumentPtr> Workspace::allReports() const {
    std::vector<TextDocumentPtr> values{};
    for (const auto& report : _reports | std::views::values) {
        values.push_back(report);
    }
    return values;
}

// does not load DF
void Workspace::addDataFrame(const DataFramePtr& df) {
    const Id id = df->id();
    if (!_dataframes.contains(id)) {
        _dataframes[id] = df;
        logger->debug("Dataframe {} added to workspace {}", df->name(), name());
    }
    // TODO fire event?
}

void Workspace::addFileGroup(const FileGroupPtr& fg) {
    const Id id = fg->id();
    if (!_fileGroups.contains(id)) {
        _fileGroups[id] = fg;
        logger->debug("File group {} added to workspace {}", fg->name(), name());
    }
    // TODO fire event?
}

// reports are keyed by their id (see setReportId()). Each generated report gets a new UUID, so a
// regenerated report is added alongside the old one; only re-adding the same report (same id) replaces it
void Workspace::addReport(const TextDocumentPtr& report) {
    if (report == nullptr) return;
    // these are unique
    const Id id = reportId(report);
    if (id.empty()) {
        logger->warn("Report without id not added to workspace {}", name());
        return;
    }
    _reports.insert_or_assign(id, report);
    logger->debug("Report {} added to workspace {}", id, name());
}

TextDocumentPtr Workspace::getReport(const Id& id) const {
    const auto it = _reports.find(id);
    return it == _reports.end() ? nullptr : it->second;
}

void Workspace::deleteReport(const TextDocumentPtr& report) {
    if (report == nullptr) return;
    // only remove the stored document itself - another report with the same id is left alone
    const Id id = reportId(report);
    const auto it = _reports.find(id);
    if (it == _reports.end() || it->second != report) return;
    _reports.erase(it);
    logger->debug("Report {} deleted from workspace {}", id, name());
}

void Workspace::addScript(const TextDocumentPtr& script) {
    if (script == nullptr) return;
    if (std::ranges::find(_scripts, script) != _scripts.end()) return;
    _scripts.push_back(script);
}

void Workspace::deleteScript(const TextDocumentPtr& script) {
    if (std::erase(_scripts, script) > 0) {
        logger->debug("Script deleted from workspace {}", name());
    }
}

void Workspace::deleteFileGroup(const Id& groupId) {
    if (_fileGroups.erase(groupId) > 0) {
        logger->debug("File group id {} deleted from workspace {}", groupId, name());
    }
    // TODO fire event?
}

// load a new dataframe into this workspace - we know little about it yet
// async
void Workspace::loadNewDataFrame(const std::filesystem::path& path, const std::vector<ColumnType>& columnTypes, const InputConversionPtr& conversion,
                                 const std::string& delim, bool hasHeader, const UserPreferenceListPtr& globalPrefs) {
    assert(columnTypes.size() > 0);
    const size64 hash = hashPath(path);
    // a previous failed load of this path must not block reopening it
    eraseFailedLoader(hash);
    if (!_loaders.contains(hash)) {
        // preferences are merged in initiateLoader
        // create metadata and set column types from field analyzer step, moderated by user type choices e.g. string is a category
        const DataFrameMetadataPtr metaData = std::make_shared<DataFrameMetadata>(columnTypes.size());
        size32 col = 0;
        for (const auto& columnType : columnTypes) metaData->setColumnType(col++, columnType);

        metaData->setDelimiter(delim);
        metaData->setHeader(hasHeader);
        // TODO column types in metadata...maybe
        // spawn thread
        initiateLoader(NO_ID, metaData, path, globalPrefs, conversion);
    }
}

// if it fails - recreated metadata from scratch
DataFrameMetadataPtr Workspace::loadDataFrameMetadata(const nlohmann::json& dfJson) {
    try {
        // get metadata first as this will impact DF data load
        const nlohmann::ordered_json metaObj = dfJson.at(DATAFRAME_META);

        DataFrameMetadataPtr metaData = std::make_shared<DataFrameMetadata>();
        metaData->load(metaObj);
        return metaData;
    } catch (const std::exception& e) {
        const std::string msg = formatString("Failed to load dataframe metadata from JSON: {}", e.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

void Workspace::handleMessage(Message& msg) {
    switch (msg.id()) {
        case DataFrameLoadedMessage::typeID: {
            const DataFrameLoadedMessage& dlm = dynamic_cast<const DataFrameLoadedMessage&>(msg);
            addDataFrame(dlm.dataFrame());
            logger->debug("Dataframe {} loaded added to workspace {}", dlm.dataFrame()->name(), _name);
            break;
        }
        case ReportCreatedMessage::typeID: {
            const ReportCreatedMessage& rcm = dynamic_cast<const ReportCreatedMessage&>(msg);
            addReport(rcm.report());
            break;
        }
        case DeleteReportMessage::typeID: {
            const DeleteReportMessage& drm = dynamic_cast<const DeleteReportMessage&>(msg);
            deleteReport(drm.report());
            break;
        }
        case ScriptCreatedMessage::typeID: {
            const ScriptCreatedMessage& scm = dynamic_cast<const ScriptCreatedMessage&>(msg);
            addScript(scm.script());
            break;
        }
        case DeleteScriptMessage::typeID: {
            const DeleteScriptMessage& dsm = dynamic_cast<const DeleteScriptMessage&>(msg);
            deleteScript(dsm.script());
            break;
        }
    }
}

// load dataframe detailed in workspace, ideally with full metadata
// if metadata is not available, will recreated it
// spawns a thread and returns
void Workspace::loadWorkspaceDataFrame(const nlohmann::json& dfJson, const UserPreferenceListPtr& globalPrefs) {
    std::string dfPath;
    try {
        std::string dfId = dfJson.at(DATAFRAME_ID);
        dfPath = dfJson.at(DATAFRAME_PATH);
        if (dfPath.empty()) {
            logger->error("Invalid dataframe in workspace [{}]: no path in workspace config: ", dfId);
            return;
        }
        // header flag is restored with the metadata
        DataFrameMetadataPtr metaData = loadDataFrameMetadata(dfJson);
        InputConversionPtr conversion = std::make_shared<InputConversion>();
        initiateLoader(dfId, metaData, dfPath, globalPrefs, conversion);
    } catch (const std::exception& err) {
        const std::string msg = formatString("Failed to load dataframe {} from workspace config: {}", dfPath, err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

/**
 * creates DF loader which spawns thread asycnhronously to do all work of DF load
 * @param dfId
 * @param metaData
 * @param path
 * @param globalPrefs
 * @param conversion
 */
void Workspace::initiateLoader(const Id& dfId, const DataFrameMetadataPtr& metaData, const std::filesystem::path& path,
                               const UserPreferenceListPtr& globalPrefs, const InputConversionPtr& conversion) {
    const size64 hash = hashPath(path);
    eraseFailedLoader(hash);
    if (!_loaders.contains(hash)) {
        std::shared_ptr<DataFrameLoader> dfl = std::make_shared<DataFrameLoader>(path, metaData, effectivePreferences(globalPrefs), conversion);
        _loaders.insert_or_assign(hash, dfl);

        // asynchronous
        dfl->spawn(dfId);
    } else {
        logger->warn("Dataframe {} already loading", path.string());
    }
}

// A failed DataFrameDataThread never emits complete(), so nothing else removes its loader:
// drop it here once finished so the same path can be loaded again.
void Workspace::eraseFailedLoader(const size64 hash) {
    const auto it = _loaders.find(hash);
    if (it == _loaders.end()) return;
    const DataFrameLoaderPtr& dfl = it->second;
    if (!dfl->hasCompleted() || !dfl->loadFailed()) return;
    logger->debug("Removing failed loader for {}", dfl->dataFrame()->filePath().string());
    _loaders.erase(it);
}

DataFrameLoaderPtr Workspace::loader(const DataFramePtr& df) const {
    const size64 hash = hashPath(df->filePath());
    const auto it = _loaders.find(hash);
    return it == _loaders.end() ? nullptr : it->second;
}

void Workspace::removeDataFrame(const Id& id) {
    auto it = _dataframes.find(id);
    if (it == _dataframes.end()) {
        logger->warn("DataFrame id {} not found in workspace {}", id, _name);
        return;
    }
    DataFramePtr d = it->second;
    // remove from FileGroups
    for (const auto& val : _fileGroups | std::views::values) {
        val->removeFrame(d);
    }

    const size64 hash = hashPath(d->filePath());
    const auto loaderIt = _loaders.find(hash);
    if (loaderIt != _loaders.end()) {
        stopLoader(loaderIt->second);
        _loaders.erase(loaderIt);
    }
    _dataframes.erase(id);

    // DF is gone, publish message
    std::shared_ptr<PubSub> ps = PubSub::instance();
    DataFrameDeletedMessage msg(id);
    ps->publish(msg);
}

void Workspace::rename(const std::string& newName) {
    _name = newName;
}

// save as JSON file. Only the directory of `p` is used: the file is written to
// <p.parent_path()>/<workspace id>.wk, so any filename component of `p` is ignored.
// Named by id rather than name so renaming a workspace does not orphan its file.
std::filesystem::path Workspace::save(const std::filesystem::path& p) {
    std::filesystem::path path(p.parent_path());
    path /= _id;
    path += FILE_EXTENSION;
    std::filesystem::create_directories(p.parent_path());

    nlohmann::ordered_json wkJson;
    wkJson[WORKSPACE_ID] = _id;
    wkJson[WORKSPACE_NAME] = _name;
    wkJson[WORKSPACE_VERSION] = _version;
    wkJson[LAST_DIR] = _lastDirectory;

    nlohmann::ordered_json preferenceArray = nlohmann::json::array();
    for (const auto& pref : _preferences->preferences()) {
        nlohmann::ordered_json prefObj;
        pref->save(prefObj);
        preferenceArray.emplace_back(prefObj);
    }
    wkJson[PREFERENCES] = preferenceArray;

    nlohmann::json dataframeArray = nlohmann::json::array();

    // just save dataframe paths and metadata
    for (const auto& df : _dataframes | std::views::values) {
        // a background DataFrameDataThread MAY be writing to this dataframe's metadata (column
        // converters/types) while loading - wait for it to finish before reading that
        // metadata here, otherwise this (UI-thread) read races those unsynchronized writes
        DataFrameLoaderPtr dfLoader = loader(df);
        if (dfLoader && !dfLoader->hasCompleted()) {
            logger->debug("Waiting for in-flight load of dataframe {} to finish before saving workspace {}", df->name(), name());
            dfLoader->dataThread()->wait();
        }

        nlohmann::ordered_json dfObj;
        dfObj[DATAFRAME_ID] = df->id();
        dfObj[DATAFRAME_PATH] = df->file();

        nlohmann::ordered_json metaObj;
        df->metadata()->save(metaObj);
        dfObj[DATAFRAME_META] = metaObj;

        dataframeArray.emplace_back(dfObj);
    }

    wkJson[DATAFRAMES] = dataframeArray;
    nlohmann::ordered_json tabArray = nlohmann::json::array();
    for (const WorkspaceTab& tab : _openTabs) {
        nlohmann::ordered_json tabObj;
        tabObj[TAB_TYPE] = tab.type;
        tabObj[TAB_ID] = tab.id;
        tabArray.emplace_back(tabObj);
    }
    wkJson[TABS] = tabArray;
    wkJson[CURRENT_TAB] = _currentTab;

    nlohmann::ordered_json groupArray = nlohmann::json::array();

    for (const auto& group : _fileGroups | std::views::values) {
        group->save(groupArray);
    }
    wkJson[GROUPS] = groupArray;

    // report
    nlohmann::ordered_json reportArray = nlohmann::json::array();

    for (const TextDocumentPtr& report : _reports | std::views::values) {
        saveReport(report, reportArray);
    }
    wkJson[REPORTS] = reportArray;

    // scripts, as plain text
    nlohmann::ordered_json scriptArray = nlohmann::json::array();
    for (const TextDocumentPtr& script : _scripts) {
        saveScript(script, scriptArray);
    }
    wkJson[SCRIPTS] = scriptArray;

    // transforms
    wkJson[TRANSFORMS] = {};

    // write to a temp file first so a failed/partial write never truncates an existing workspace file
    std::filesystem::path tempPath = path;
    tempPath += ".tmp";
    {
        std::ofstream out(tempPath.string());
        if (!out.is_open()) {
            throw SaveException("Failed to create workspace file for writing. Path: {}", tempPath.string());
        }
        out << std::setw(4) << wkJson;
        out.close();
        if (out.fail()) {
            std::error_code ignored;
            std::filesystem::remove(tempPath, ignored);
            throw SaveException("Failed to write workspace file. Path: {}", path.string());
        }
    }

    std::error_code ec;
    std::filesystem::rename(tempPath, path, ec);  // replaces an existing file
    if (ec) {
        std::filesystem::remove(tempPath, ec);
        throw SaveException("Failed to replace workspace file. Path: {}", path.string());
    }
    return path;
}

/**
 * One-time migration from name-based (<name>.wk) to id-based (<id>.wk) workspace files. Renames every
 * workspace file in `dir` whose stem is not the id stored inside it. Idempotent and never throws: an
 * unreadable file or an existing <id>.wk target is logged and skipped (and not mapped, so references to it stay valid).
 * @return old file stem / workspace name -> id, for remapping workspace references in the application
 * configuration. Renamed stems take priority over names, as a name may be shared by several workspaces.
 */
std::unordered_map<std::string, Id> Workspace::migrateWorkspaceFiles(const std::filesystem::path& dir) {
    std::unordered_map<std::string, Id> renamed;
    std::unordered_map<std::string, Id> byName;

    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) return renamed;

    // directory_iterator's increment can still throw
    try {
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            const std::filesystem::path& path = entry.path();
            if (path.extension() != FILE_EXTENSION) continue;
            try {
                std::ifstream f(path);
                const nlohmann::json tbl = nlohmann::json::parse(f);
                f.close();  // Windows can't rename a file that is still open
                const Id id = tbl.at(WORKSPACE_ID).get<std::string>();
                const std::string name = tbl.value(WORKSPACE_NAME, std::string());
                if (id.empty()) continue;

                const std::string stem = path.stem().string();
                if (stem == id) {
                    if (!name.empty()) byName.try_emplace(name, id);
                    continue;
                }

                std::filesystem::path target(dir);
                target /= id;
                target += FILE_EXTENSION;
                if (std::filesystem::exists(target)) {
                    logger->warn("Workspace file [{}] not migrated: [{}] already exists", path.string(), target.string());
                    continue;
                }
                std::filesystem::rename(path, target);
                renamed.try_emplace(stem, id);
                if (!name.empty()) byName.try_emplace(name, id);
                logger->info("Workspace file migrated: [{}] -> [{}]", path.string(), target.string());
            } catch (const std::exception& e) {
                logger->warn("Workspace file [{}] not migrated: {}", path.string(), e.what());
            }
        }
    } catch (const std::exception& e) {
        logger->warn("Workspace directory [{}] could not be fully scanned: {}", dir.string(), e.what());
    }
    if (ec) logger->warn("Workspace directory [{}] could not be scanned: {}", dir.string(), ec.message());

    renamed.merge(byName);  // keeps existing (renamed stem) entries on key collisions
    return renamed;
}

// load from json file
std::shared_ptr<Workspace> Workspace::load(const std::filesystem::path& path, const UserPreferenceListPtr& globalPrefs) {
    try {
        if (!std::filesystem::exists(path)) {
            throw LoadException("Workspace config file [" + path.string() + "] not found");
        }

        std::ifstream f(path);
        nlohmann::json tbl = nlohmann::json::parse(f);

        // required keys - at() throws on a missing key rather than inserting null
        const Id id = tbl.at(WORKSPACE_ID).get<std::string>();
        const std::string name = tbl.at(WORKSPACE_NAME).get<std::string>();
        // optional
        const std::string lastDir = tbl.value(LAST_DIR, std::string());

        WorkspacePtr wk = std::make_shared<Workspace>(id, name);
        wk->updateLastDirectory(lastDir);

        // workspace preference overrides - optional, older workspace files have none
        if (tbl.contains(PREFERENCES)) {
            for (const auto& item : tbl[PREFERENCES]) {
                // one bad preference must not abort the whole load
                try {
                    UserPreferencePtr pref = std::make_shared<UserPreference>();
                    pref->load(item);
                    wk->_preferences->addPreference(std::move(pref));
                } catch (const std::exception& e) {
                    logger->warn("Skipping invalid preference in workspace [{}]: {}", name, e.what());
                }
            }
        }

        // Load data frames first
        const nlohmann::json& dfArray = tbl[DATAFRAMES];

        for (const nlohmann::json& item : dfArray) {
            // async. One bad entry must not abort the whole load: loaders already spawned for earlier
            // entries are still running and would be torn down with the half-built workspace
            try {
                wk->loadWorkspaceDataFrame(item, globalPrefs);
            } catch (const std::exception& e) {
                // already logged by loadWorkspaceDataFrame; skip this dataframe but keep the rest
                logger->warn("Skipping failed dataframe load in workspace [{}]: {}", name, e.what());
            }
        }

        // wait for all of the DFs to load: the file groups below reference dataframes by id, so
        // each spawned loader's DataFrameDataThread must finish (and its dataframe be registered)
        // before FileGroup::load() can resolve them (mirrors the wait done in save() for the same
        // reason).
        for (auto it = wk->_loaders.begin(); it != wk->_loaders.end();) {
            const DataFrameLoaderPtr dfl = it->second;
            dfl->dataThread()->wait();
            if (dfl->loadFailed()) {
                logger->error("Workspace [{}] failed to load dataframe from [{}] - not adding it to the workspace", name,
                              dfl->dataFrame()->filePath().string());
                // drop the failed loader so the file can be reopened later
                it = wk->_loaders.erase(it);
                continue;
            }
            wk->addDataFrame(dfl->dataFrame());
            ++it;
        }

        // Load file groups
        const nlohmann::json& grpArray = tbl[GROUPS];
        for (const auto& item : grpArray) {
            // one bad group must not abort the whole load
            try {
                FileGroupPtr grp = FileGroup::load(item, wk->_dataframes);
                wk->addFileGroup(grp);
            } catch (const std::exception& e) {
                logger->warn("Skipping failed group load in workspace [{}]: {}", name, e.what());
            }
        }

        // Load reports - optional, older workspace files have none
        if (tbl.contains(REPORTS)) {
            for (const auto& item : tbl[REPORTS]) {
                // one bad report must not abort the whole load
                try {
                    wk->addReport(loadReport(item));
                } catch (const std::exception& e) {
                    // already logged by loadReport
                    logger->warn("Skipping failed report load in workspace [{}]: {}", name, e.what());
                }
            }
        }
        // optional - older workspace files do not have scripts
        if (tbl.contains(SCRIPTS)) {
            for (const auto& item : tbl[SCRIPTS]) {
                // one bad script must not abort the whole load
                try {
                    wk->addScript(loadScript(item));
                } catch (const std::exception& e) {
                    // already logged by loadScript
                    logger->warn("Skipping failed script load in workspace [{}]: {}", name, e.what());
                }
            }
        }

        // open tabs - only recorded from version "2" on, older files always wrote an empty array
        const std::string version = tbl.value(WORKSPACE_VERSION, std::string(FIRST_VERSION));
        if (version != FIRST_VERSION && tbl.contains(TABS)) {
            std::vector<WorkspaceTab> tabs;
            for (const auto& item : tbl[TABS]) {
                // one bad tab must not abort the whole load
                try {
                    WorkspaceTab tab;
                    tab.type = item.at(TAB_TYPE).get<std::string>();
                    tab.id = item.at(TAB_ID).get<std::string>();
                    tabs.emplace_back(std::move(tab));
                } catch (const std::exception& e) {
                    logger->warn("Skipping invalid tab in workspace [{}]: {}", name, e.what());
                }
            }
            wk->setOpenTabs(tabs, tbl.value(CURRENT_TAB, -1));
        }
        return wk;
    } catch (const std::exception& err) {
        const std::string msg = formatString("Workspace config [{}] load failed unexpectedly: {}", path.string(), err.what());
        logger->error(msg);
        throw LoadException(msg);
    }
}

void Workspace::setOpenTabs(const std::vector<WorkspaceTab>& tabs, int currentTab) {
    _openTabs = tabs;
    _currentTab = currentTab >= 0 && currentTab < static_cast<int>(tabs.size()) ? currentTab : -1;
    _openTabsRecorded = true;
}

const std::vector<WorkspaceTab>& Workspace::openTabs() const {
    return _openTabs;
}

int Workspace::currentTab() const {
    return _currentTab;
}

bool Workspace::openTabsRecorded() const {
    return _openTabsRecorded;
}

DataFramePtr Workspace::getDataFrameByName(const std::string& name) const {
    for (const auto& value : _dataframes | std::views::values) {
        if (value->name() == name) return value;
    }
    return nullptr;
}

// fresh list of workspace overrides merged over the current global prefs, so later global edits are picked up
UserPreferenceListPtr Workspace::effectivePreferences(const UserPreferenceListPtr& globalPrefs) const {
    UserPreferenceListPtr merged = std::make_shared<UserPreferenceList>();
    for (const auto& pref : _preferences->preferences()) {
        merged->addPreference(std::make_shared<UserPreference>(*pref));
    }
    if (globalPrefs != nullptr) merged->merge(*globalPrefs, Merge::LOCAL_OVERRIDES);
    return merged;
}

DataFramePtr Workspace::getDataFrame(const Id& id) const {
    const auto it = _dataframes.find(id);
    return it == _dataframes.end() ? nullptr : it->second;
}

int Workspace::groupCount() const {
    return static_cast<int>(_fileGroups.size());
}

int Workspace::dataFrameCount() const {
    return static_cast<int>(_dataframes.size());
}

int Workspace::reportCount() const {
    return static_cast<int>(_reports.size());
}

std::vector<TextDocumentPtr> Workspace::allScripts() const {
    return _scripts;
}

int Workspace::scriptCount() const {
    return static_cast<int>(_scripts.size());
}

const Id& Workspace::id() const {
    return _id;
}

const std::string& Workspace::version() const {
    return _version;
}

const std::string& Workspace::name() const {
    return _name;
}

const std::string& Workspace::lastDirectory() const {
    return _lastDirectory;
}

void Workspace::updateLastDirectory(const std::string& directory) {
    _lastDirectory = directory;
}

FileGroupPtr Workspace::getFileGroup(const Id& id) const {
    const auto it = _fileGroups.find(id);
    return it == _fileGroups.end() ? nullptr : it->second;
}

UserPreferenceListPtr Workspace::preferences() const {
    return _preferences;
}

size64 Workspace::hashPath(const std::filesystem::path& path) {
    // avoid std::filesystem::canonical, as it throws filesystem_error when the path doesn't exist
    // we should accept paths that do not exist (yet)
    return crc64(weakly_canonical(path).string());
}

}  // namespace dtp
