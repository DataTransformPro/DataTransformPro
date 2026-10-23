#include "FileController.h"
#include <QDir>
#include <QFileDialog>
#include "spdlog/spdlog.h"
#include "spdlog/sinks/basic_file_sink.h"
#include <filesystem>
#include <fstream>
#include "core/PubSub.h"
#include "DelimiterAnalyzer.h"
#include "core/Preference.h"
#include "default/DefaultTheme.h"
#include "io/Directory.h"
#include "model/PreferenceUpdatedMessage.h"
#include "model/RenameMessage.h"
#include "model/ReportMessage.h"
#include "model/Script.h"
#include "model/ScriptMessage.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrameLoader.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/DataFrameTab.h"
#include "qt/ErrorDialog.h"
#include "qt/FieldAnalyzerDialog.h"
#include "qt/FilterTable.h"
#include "qt/RenameDialog.h"
#include "qt/model/DataFrameQtSortModel.h"
#include "qt/model/DataFrameQtModel.h"
#include "qt/model/FilterQtModel.h"
#include "qt/model/TableUI.h"
#include "qt/tab/TabUtil.h"

#include <QMessageBox>
#include <QTextBrowser>
#include <QTabBar>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("FileController", LOG_FILE());

FileController::FileController(QMainWindow* window) : _parent(window), _tree(nullptr), _tab(nullptr), _applicationPreferences(nullptr) {
    _workspace = std::make_shared<Workspace>();  // default

    PubSub::instance()->subscribe(LoadNewDataFrameMessage::typeID, this);
    PubSub::instance()->subscribe(DataFrameDeletedMessage::typeID, this);
    PubSub::instance()->subscribe(DataFramePrepareDeleteMessage::typeID, this);
    PubSub::instance()->subscribe(DataFrameLoadedMessage::typeID, this);
    PubSub::instance()->subscribe(SaveReportMessage::typeID, this);
    PubSub::instance()->subscribe(DeleteReportMessage::typeID, this);
    PubSub::instance()->subscribe(SaveScriptMessage::typeID, this);
    PubSub::instance()->subscribe(DeleteScriptMessage::typeID, this);
    PubSub::instance()->subscribe(RenameMessage::typeID, this);
    PubSub::instance()->subscribe(PreferenceUpdatedMessage::typeID, this);
}

FileController::~FileController() {
    PubSub::instance()->unsubscribe(LoadNewDataFrameMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFrameDeletedMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFramePrepareDeleteMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFrameLoadedMessage::typeID, this);
    PubSub::instance()->unsubscribe(SaveReportMessage::typeID, this);
    PubSub::instance()->unsubscribe(DeleteReportMessage::typeID, this);
    PubSub::instance()->unsubscribe(SaveScriptMessage::typeID, this);
    PubSub::instance()->unsubscribe(DeleteScriptMessage::typeID, this);
    PubSub::instance()->unsubscribe(RenameMessage::typeID, this);
    PubSub::instance()->unsubscribe(PreferenceUpdatedMessage::typeID, this);
}

/**
 * This needs to be called after the application UI is initialized.
 * @param t
 * @param tabContainer
 */
void FileController::initializeUI(WorkspaceTree* t, QTabWidget* tabContainer) {
    if (t == nullptr || tabContainer == nullptr) throw std::invalid_argument("UI containers are null. Application UI not created or corrupted.");
    _tree = t;
    _tab = tabContainer;

    connect(_tree, &WorkspaceTree::deleteDataFrameRequested, this, &FileController::deleteDataFrame);
    connect(_tree, &WorkspaceTree::workspaceRenameCommitted, this, &FileController::renameWorkspace);
    connect(_tree, &WorkspaceTree::renameDocumentRequested, this, &FileController::showRenameDialog);
}

void FileController::setApplicationPreferences(const UserPreferenceListPtr& prefs) {
    _applicationPreferences = prefs;
}

const UserPreferenceListPtr& FileController::applicationPreferences() const {
    return _applicationPreferences;
}

const std::shared_ptr<Workspace>& FileController::workspace() const {
    return _workspace;
}

void FileController::setConfiguration(const ApplicationConfigurationPtr& config) {
    _config = config;
}

void FileController::newWorkspace() {
    // model
    _workspace = std::make_shared<Workspace>(std::string("New Workspace"));

    // ui
    if (_tree) _tree->setWorkspace(_workspace);

    // event
    const std::shared_ptr<PubSub> ps = PubSub::instance();
    WorkspaceCreatedMessage msg(_workspace);
    ps->publish(msg);
}

// TODO remove vs unload
void FileController::removeWorkspace() {
    if (_workspace == nullptr) return;

    const std::shared_ptr<PubSub> ps = PubSub::instance();
    WorkspaceDeletedMessage msg(_workspace);
    ps->publish(msg);

    if (_tab) {
        // now ready to delete tabs in reverse order so indexes access does not fail. Report and
        // script tabs go too - their documents belong to the workspace being removed
        for (int i = _tab->count() - 1; i > -1; i--) {
            QWidget* page = _tab->widget(i);
            _tab->removeTab(i);
            // removeTab() leaves the widget alive; dataframe models are children of the tab so die with it
            page->deleteLater();
        }
    }
    clearTabRestore();
    _workspace.reset();
}

/**
 * Called on startup (_workspace is null) and from File -> Open Workspace. The current workspace is
 * only removed once the new one has loaded, so a failed load leaves it in place.
 * @param workspacePath includes workspace file name
 * @param workspaceName
 */
void FileController::loadWorkspace(const std::filesystem::path& workspacePath, const std::string& workspaceName) {
    logger->info("Loading workspace {} from path: {}", workspaceName, workspacePath.string());

    WorkspacePtr loaded = Workspace::load(workspacePath, _applicationPreferences);
    removeWorkspace();
    _workspace = std::move(loaded);
    if (_tree) _tree->setWorkspace(_workspace);

    if (_workspace->openTabsRecorded()) {
        _restoreTabs = _workspace->openTabs();
        _restoreCurrentTab = _workspace->currentTab();
        // kept in a local: ranging over *allDataFrames() would free the vector before the loop runs
        const DataFrameVectorPtr dataFrames = _workspace->allDataFrames();
        for (const DataFramePtr& df : *dataFrames) {
            const WorkspaceTab tab{std::string(WorkspaceTab::DATAFRAME), df->id()};
            if (std::ranges::find(_restoreTabs, tab) == _restoreTabs.end()) _restoreHiddenDataFrames.insert(df->id());
        }
    }

    // dataframes added to UI in message handlers, as the process is asynchronous
    logger->info("Workspace {} loaded", _workspace->name());
}

// Load new data frame into workspace
void FileController::loadNewDataFrame(const UserPreferenceListPtr& globalPrefs) const {
    if (!_workspace) throw std::runtime_error("No workspace loaded");

    std::string lastDir = _workspace->lastDirectory();
    if (lastDir.empty()) lastDir = homeDirectory();
    const QString fileName = QFileDialog::getOpenFileName(_parent, "Open File", QString::fromStdString(lastDir),
                                                          "All Supported Files (*.csv *.txt *.tsv);;CSV Files (*.csv);;Text Files (*.txt);;Tab Files (*.tsv)");
    if (fileName.isEmpty()) return;

    std::filesystem::path path(fileName.toStdU16String());
    DelimiterAnalyzerPtr analyzer = std::make_shared<DelimiterAnalyzer>(sampleFile(path, 60));
    analyzer->analyzeFully();
    // a single line is either a header-only file or one data row - analyze it as data and let the user decide
    if (analyzer->isEmptyFile()) analyzer->analyzeFully(false);

    if (analyzer->isEmptyFile()) {
        QMessageBox::warning(_parent, "Empty File", QString("Data file %1 was empty. File load aborted.").arg(QString::fromStdU16String(path.u16string())));
    } else {
        FieldAnalyzerDialog dialog(analyzer);
        if (dialog.exec() == QDialog::Accepted) {
            InputConversionPtr conv = dialog.results();
            std::vector<ColumnType> userTypeSelection = dialog.outputTypes();
            std::string delim = dialog.delimiter();
            bool hasHeader = dialog.hasHeader();
            doLoadNewDataFrame(path, conv, globalPrefs, userTypeSelection, delim, hasHeader);
        }
    }
}

// load new DF into workspace - IMPL
void FileController::doLoadNewDataFrame(const std::filesystem::path& path, const InputConversionPtr& conversion, const UserPreferenceListPtr& globalPrefs,
                                        const std::vector<ColumnType>& columnTypes, const std::string& delim, bool hasHeader) const {
    // we have conversions from end-user here
    if (!_workspace) throw std::runtime_error("No workspace loaded");

    _workspace->loadNewDataFrame(path, columnTypes, conversion, delim, hasHeader, globalPrefs);
}

void FileController::handleMessage(Message& msg) {
    switch (msg.id()) {
        case DataFramePrepareDeleteMessage::typeID: {
            const DataFramePrepareDeleteMessage& dm = dynamic_cast<const DataFramePrepareDeleteMessage&>(msg);
            deleteDataFrameUI(dm.dataFrame());
            break;
        }
        case DataFrameLoadedMessage::typeID: {
            const DataFrameLoadedMessage& dm = dynamic_cast<const DataFrameLoadedMessage&>(msg);
            addDataFrameUI(dm.dataFrame());
            break;
        }
        case LoadNewDataFrameMessage::typeID: {
            break;
        }
        case DataFrameDeletedMessage::typeID: {
            break;
        }
        case SaveReportMessage::typeID: {
            const SaveReportMessage& sm = dynamic_cast<const SaveReportMessage&>(msg);
            saveReport(sm.report());
            break;
        }
        case DeleteReportMessage::typeID: {
            const DeleteReportMessage& dm = dynamic_cast<const DeleteReportMessage&>(msg);
            deleteReport(dm.report());
            break;
        }
        case SaveScriptMessage::typeID: {
            const SaveScriptMessage& sm = dynamic_cast<const SaveScriptMessage&>(msg);
            saveScript(sm.script());
            break;
        }
        case DeleteScriptMessage::typeID: {
            const DeleteScriptMessage& dm = dynamic_cast<const DeleteScriptMessage&>(msg);
            deleteScript(dm.script());
            break;
        }
        case RenameMessage::typeID: {
            const RenameMessage& rm = dynamic_cast<const RenameMessage&>(msg);
            renameDocumentTabs(rm.document(), rm.newName());
            break;
        }
        case PreferenceUpdatedMessage::typeID: {
            // the dialog edits _applicationPreferences in place, so re-read fonts for every open tab
            applyFontPreferences(_tab, _applicationPreferences);
            break;
        }
    }
}

void FileController::deleteDataFrameUI(const Id& id) const {
    if (_tab == nullptr || _workspace == nullptr) return;
    const DataFramePtr df = _workspace->getDataFrame(id);
    if (df != nullptr) {
        DataFrameTab* frameTab = findTabByName(_tab, df->name());
        if (frameTab != nullptr) {
            const int idx = _tab->indexOf(frameTab);
            if (idx < 0) {
                logger->error("DataFrame {} tab not found in tab container", id);
                return;
            }
            _tab->removeTab(idx);
            // the models are children of the tab so are destroyed with it
            frameTab->deleteLater();
        } else {
            logger->debug("DataFrame {} has no tab (closed by user)", id);
        }
    } else
        logger->error("DataFrame {} not found in workspace", id);
}

void FileController::deleteDataFrame(const Id& id) const {
    if (_workspace == nullptr) return;
    try {
        // tabs are closed while the dataframe is still in the workspace (deleteDataFrameUI looks it up)
        std::shared_ptr<PubSub> ps = PubSub::instance();
        DataFramePrepareDeleteMessage msg(id);
        ps->publish(msg);

        if (_tree) _tree->removeDataFrame(id);

        _workspace->removeDataFrame(id);  // dataframe is GONE, also removed from its groups
    } catch (std::exception& e) {
        logger->critical("FileController::deleteDataFrame: unhandled exception {}", e.what());
    }
}

// writes text to path, false (and logged) on failure
static bool writeTextFile(const std::string& text, const std::filesystem::path& path) {
    try {
        std::ofstream out(path);
        if (!out) {
            logger->error("cannot open {} for writing", path.string());
            return false;
        }
        out << text;
        if (!out) {
            logger->error("write to {} failed", path.string());
            return false;
        }
        logger->info("Saved {}", path.string());
        return true;
    } catch (const std::exception& e) {
        logger->error("writing {} failed: {}", path.string(), e.what());
        return false;
    }
}

void FileController::saveReport(const TextDocumentPtr& report) const {
    if (report == nullptr) return;

    std::string lastDir = _workspace == nullptr ? "" : _workspace->lastDirectory();
    if (lastDir.empty()) lastDir = homeDirectory();
    const QString fileName = QFileDialog::getSaveFileName(_parent, "Save Report", QString::fromStdString(lastDir), "HTML Files (*.html);;All Files (*)");
    if (fileName.isEmpty()) return;

    const std::filesystem::path path(fileName.toStdU16String());
    if (!writeReport(report, path)) {
        showWarningDialog("Save Report", "Report could not be saved to " + path.string(), logger);
    }
}

bool FileController::writeReport(const TextDocumentPtr& report, const std::filesystem::path& path) {
    if (report == nullptr) return false;
    return writeTextFile(report->toHtml().toStdString(), path);
}

// closes and deletes the tabs whose objectName is id - report and script tabs are named by their document id
static void closeTabsWithId(QTabWidget* tab, const Id& id) {
    // an empty id would match every tab without an objectName
    if (tab == nullptr || id.empty()) return;
    const QString tabId = QString::fromStdString(id);
    for (int i = tab->count() - 1; i >= 0; --i) {
        QWidget* widget = tab->widget(i);
        if (widget->objectName() != tabId) continue;
        tab->removeTab(i);
        widget->deleteLater();
    }
}

void FileController::deleteReport(const TextDocumentPtr& report) const {
    if (report == nullptr) return;
    // the report tab's objectName is the report id (see ReportController::showReport)
    closeTabsWithId(_tab, reportId(report));
    if (_tree) _tree->removeReport(report);
}

void FileController::saveScript(const TextDocumentPtr& script) const {
    if (script == nullptr) return;

    std::string lastDir = _workspace == nullptr ? "" : _workspace->lastDirectory();
    if (lastDir.empty()) lastDir = homeDirectory();
    QString fileName = script->metaInformation(QTextDocument::DocumentTitle);
    if (fileName.isEmpty()) fileName = "MyScript.txt";
    const QString fileNameChosen = QFileDialog::getSaveFileName(_parent, "Save Script", fileName, "All Files (*)");
    if (fileNameChosen.isEmpty()) return;

    const std::filesystem::path path(fileNameChosen.toStdU16String());
    if (!writeScript(script, path)) {
        showWarningDialog("Save Script", "Script could not be saved to " + path.string(), logger);
    }
}

bool FileController::writeScript(const TextDocumentPtr& script, const std::filesystem::path& path) {
    if (script == nullptr) return false;
    return writeTextFile(script->toPlainText().toStdString(), path);
}

void FileController::deleteScript(const TextDocumentPtr& script) const {
    if (script == nullptr) return;
    // the script tab's objectName is the script id (see ScriptController::showReport)
    closeTabsWithId(_tab, scriptId(script));
    if (_tree) _tree->removeScript(script);
}

bool FileController::renameDocument(const TextDocumentPtr& document, const std::string& newName) {
    if (document == nullptr) return false;
    const QString name = QString::fromStdString(newName).trimmed();
    const QString oldName = document->metaInformation(QTextDocument::DocumentTitle);
    if (name.isEmpty() || name == oldName) return false;

    // the title is the tab title and save file name, and is persisted with the workspace
    document->setMetaInformation(QTextDocument::DocumentTitle, name);
    RenameMessage msg(document, oldName.toStdString(), name.toStdString());
    PubSub::instance()->publish(msg);
    return true;
}

void FileController::showRenameDialog(const TextDocumentPtr& document, const std::string& currentName) const {
    if (document == nullptr) return;
    RenameDialog dialog("Rename", currentName, _parent);
    if (dialog.exec() != QDialog::Accepted) return;
    renameDocument(document, dialog.name());
}

// report and script tabs are QTextBrowsers showing the shared document
void FileController::renameDocumentTabs(const TextDocumentPtr& document, const std::string& name) const {
    if (_tab == nullptr || document == nullptr) return;
    for (int i = 0; i < _tab->count(); ++i) {
        const auto* browser = qobject_cast<QTextBrowser*>(_tab->widget(i));
        if (browser == nullptr || browser->document() != document.get()) continue;
        _tab->setTabText(i, QString::fromStdString(name));
    }
}

void FileController::renameWorkspace(const std::string& newName) const {
    if (_workspace == nullptr) return;
    const std::string oldName = _workspace->name();
    if (newName.empty()) {
        if (_tree) _tree->setWorkspaceName(oldName);  // undo
        return;
    }
    if (newName == oldName) {
        logger->debug("Workspace not renamed, as new name same as old name: {} -> {}", oldName, newName);
        return;
    }
    _workspace->rename(newName);

    std::shared_ptr<PubSub> ps = PubSub::instance();
    RenamedWorkspaceMessage msg(_workspace, oldName, newName);
    ps->publish(msg);
}

/**
 * @param df  Tab click updates tree
 */
void FileController::selectDataFrame(const std::string& df) const {
    if (_tree == nullptr) return;
    _tree->selectTreeItem(df);
}

void FileController::showDataFrame(const std::string& name) const {
    if (_tab == nullptr || _workspace == nullptr) return;

    DataFrameTab* frameTab = findTabByName(_tab, name);
    if (frameTab == nullptr) {
        // tab was closed by the user - the dataframe is still loaded, so just rebuild its view
        const DataFramePtr df = _workspace->getDataFrameByName(name);
        if (df == nullptr) {
            logger->warn("DataFrame {} not found in workspace, no tab to show", name);
            return;
        }
        frameTab = addDataFrameTab(df);
    }
    if (frameTab != nullptr) _tab->setCurrentWidget(frameTab);
}

void FileController::addDataFrameUI(const DataFramePtr& dataframe) {
    // do not use shared_ptr as these go out of scope when this function completes
    // and nothing gets added to tree.
    if (_tree) _tree->addDataFrame(dataframe);

    // a loaded workspace only reopens the tabs that were open when it was saved
    if (_restoreHiddenDataFrames.erase(dataframe->id()) > 0) return;
    if (DataFrameTab* frameTab = addDataFrameTab(dataframe)) placeRestoredTab(frameTab);
}

std::optional<WorkspaceTab> FileController::workspaceTab(const QWidget* page) const {
    if (page == nullptr) return std::nullopt;

    if (const DataFrameTab* df = dynamic_cast<const DataFrameTab*>(page)) return WorkspaceTab{std::string(WorkspaceTab::DATAFRAME), df->id()};

    // report and script tabs' objectName is the report/script id (see ReportController/ScriptController::showReport)
    const QString kind = page->property(TAB_KIND_PROPERTY).toString();
    if (kind == TAB_KIND_REPORT) return WorkspaceTab{std::string(WorkspaceTab::REPORT), page->objectName().toStdString()};
    if (kind == TAB_KIND_SCRIPT) return WorkspaceTab{std::string(WorkspaceTab::SCRIPT), page->objectName().toStdString()};
    return std::nullopt;
}

const std::vector<WorkspaceTab>& FileController::tabsToRestore() const {
    return _restoreTabs;
}

void FileController::placeRestoredTab(QWidget* page) const {
    if (_tab == nullptr) return;
    const std::optional<WorkspaceTab> tab = workspaceTab(page);
    if (!tab) return;
    const auto savedPosition = [this](const WorkspaceTab& t) { return std::ranges::find(_restoreTabs, t) - _restoreTabs.begin(); };
    const auto position = savedPosition(*tab);
    if (position == std::ssize(_restoreTabs)) return;  // not a restored tab

    // tabs arrive in any order (dataframes as their loads complete), so put this one straight
    // after the last open tab that was saved before it
    const int from = _tab->indexOf(page);
    int to = 0;
    int remaining = 0;  // index in the tab bar with this page taken out
    for (int i = 0; i < _tab->count(); ++i) {
        if (i == from) continue;
        ++remaining;
        const std::optional<WorkspaceTab> other = workspaceTab(_tab->widget(i));
        if (other && savedPosition(*other) < position) to = remaining;
    }
    if (from != to) _tab->tabBar()->moveTab(from, to);
    if (position == _restoreCurrentTab) _tab->setCurrentWidget(page);
}

void FileController::selectRestoredCurrentTab() const {
    if (_tab == nullptr || _restoreCurrentTab < 0) return;
    const WorkspaceTab& current = _restoreTabs[_restoreCurrentTab];
    for (int i = 0; i < _tab->count(); ++i) {
        if (workspaceTab(_tab->widget(i)) == current) {
            _tab->setCurrentIndex(i);
            return;
        }
    }
}

void FileController::clearTabRestore() {
    _restoreTabs.clear();
    _restoreCurrentTab = -1;
    _restoreHiddenDataFrames.clear();
}

DataFrameTab* FileController::addDataFrameTab(const DataFramePtr& dataframe) const {
    // nothing to show the frame in - bail before allocating an unparented tab that would leak
    if (_tab == nullptr) return nullptr;

    DataFrameTab* dataFrameTab = new DataFrameTab(dataframe->name());
    dataFrameTab->setId(dataframe->id());
    applyFontPreferences(dataFrameTab, _applicationPreferences);  // before determineColumnWidths() below, which measures with these fonts
    _tab->addTab(dataFrameTab, dataframe->name().c_str());

    UserPreferencePtr themePtr = _applicationPreferences ? _applicationPreferences->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME) : nullptr;
    ThemePtr theme;
    if (themePtr != nullptr && _config)
        theme = _config->theme(themePtr->value());
    else
        theme = defaultTheme();

    DataFrameQtModel* m = new DataFrameQtModel(dataframe, _applicationPreferences, theme, dataFrameTab);
    DataFrameQtSortModel* sortedModel = new DataFrameQtSortModel(dataFrameTab);
    sortedModel->setSourceModel(m);
    dataFrameTab->tableView()->setModel(sortedModel);
    // Sorting is enabled once the load completes (DataFrameTab::handleMessage,
    // DataFrameLoadedMessage) and not here.

    // filter table has single row always and sits above data table
    const dtp::FilterTablePtr filterTable = dtp::filterTable(dataframe->columnNames());
    dtp::FilterQtModel* filter = new dtp::FilterQtModel(filterTable, dataFrameTab);
    QTableView* filterView = dataFrameTab->filterView();
    filterView->setModel(filter);

    // update summary fields and column widths
    dataFrameTab->determineColumnWidths();
    dataFrameTab->restoreUserModifiedColumnWidths();
    dataFrameTab->setColumns(dataframe->columnCount());
    dataFrameTab->setRows(dataframe->rowCount());

    // hookup model events and other things
    dataFrameTab->processModelAdded();
    return dataFrameTab;
}

void FileController::saveWorkspace() const {
    if (_tab == nullptr || _workspace == nullptr) return;

    std::filesystem::path workspacePath(homeDirectory());
    workspacePath /= DIR_DTP;
    workspacePath /= DIR_WORKSPACE;
    workspacePath /= _workspace->id();
    workspacePath += Workspace::FILE_EXTENSION;

    // save column widths set by user - report and script tabs have no columns, so are skipped
    for (int i = 0; i < _tab->count(); ++i) {
        const DataFrameTab* dataFrameTab = dynamic_cast<DataFrameTab*>(_tab->widget(i));
        if (dataFrameTab != nullptr) dataFrameTab->saveColumnWidths();
    }

    // open tabs, reopened when the workspace is next loaded
    std::vector<WorkspaceTab> openTabs;
    int currentTab = -1;
    for (int i = 0; i < _tab->count(); ++i) {
        const std::optional<WorkspaceTab> tab = workspaceTab(_tab->widget(i));
        if (!tab) continue;
        if (i == _tab->currentIndex()) currentTab = static_cast<int>(openTabs.size());
        openTabs.emplace_back(*tab);
    }
    _workspace->setOpenTabs(openTabs, currentTab);

    _workspace->save(workspacePath);
    logger->info("workspace saved: {} ", _workspace->id());
}

}  // namespace dtp
