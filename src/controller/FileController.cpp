#include "FileController.h"
#include <QFileDialog>
#include "spdlog/spdlog.h"
#include "spdlog/sinks/basic_file_sink.h"
#include <filesystem>
#include "core/PubSub.h"
#include "DelimiterAnalyzer.h"
#include "core/Preference.h"
#include "io/Directory.h"
#include "model/DefaultTheme.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrameLoader.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/DataFrameTab.h"
#include "qt/FieldAnalyzerDialog.h"
#include "qt/FilterTable.h"
#include "qt/model/DataFrameQtSortModel.h"
#include "qt/model/DataFrameQtModel.h"
#include "qt/model/FilterQtModel.h"
#include "qt/model/TableUI.h"
#include "qt/tab/TabUtil.h"

#include <QMessageBox>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("FileController", LOG_FILE());

FileController::FileController(QMainWindow* window) : _parent(window), _tree(nullptr), _tab(nullptr), _applicationPreferences(nullptr) {
    _workspace = std::make_shared<Workspace>();  // default

    PubSub::instance()->subscribe(LoadNewDataFrameMessage::typeID, this);
    PubSub::instance()->subscribe(DataFrameDeletedMessage::typeID, this);
    PubSub::instance()->subscribe(DataFramePrepareDeleteMessage::typeID, this);
    PubSub::instance()->subscribe(DataFrameLoadedMessage::typeID, this);
}

FileController::~FileController() {
    PubSub::instance()->unsubscribe(LoadNewDataFrameMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFrameDeletedMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFramePrepareDeleteMessage::typeID, this);
    PubSub::instance()->unsubscribe(DataFrameLoadedMessage::typeID, this);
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
}

void FileController::setApplicationPreferences(const UserPreferenceListPtr& prefs) {
    _applicationPreferences = prefs;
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
        // now ready to delete tabs in reverse order so indexes access does not fail
        for (int i = _tab->count() - 1; i > -1; i--) {
            DataFrameTab* dfTab = dynamic_cast<DataFrameTab*>(_tab->widget(i));
            if (dfTab == nullptr) continue;
            _tab->removeTab(i);
            // removeTab() leaves the widget alive; the models are children of the tab so die with it
            dfTab->deleteLater();
        }
    }
    _workspace.reset();
}

/**
 * Called on startup and from File -> Open Workspace (after removeWorkspace(), so _workspace may be null)
 * @param workspacePath includes workspace file name
 * @param workspaceName
 */
void FileController::loadWorkspace(const std::filesystem::path& workspacePath, const std::string& workspaceName) {
    logger->info("Loading workspace {} from path: {}", workspaceName, workspacePath.string());

    _workspace = Workspace::load(workspacePath, _applicationPreferences);
    if (_tree) _tree->setWorkspace(_workspace);

    // dataframes added to UI in message handlers, as the process is asynchronous
    logger->info("Workspace {} loaded", _workspace->name());
}

// Load new data frame into workspace
void FileController::loadNewDataFrame(const UserPreferenceListPtr& globalPrefs) const {
    if (!_workspace)
        throw std::runtime_error("No workspace loaded");

    std::string lastDir = _workspace->lastDirectory();
    if (lastDir.empty()) lastDir = homeDirectory();
    const QString fileName = QFileDialog::getOpenFileName(_parent, "Open File", QString::fromStdString(lastDir),
                                                          "All Supported Files (*.csv *.txt *.tsv);;CSV Files (*.csv);;Text Files (*.txt);;Tab Files (*.tsv)");
    if (fileName.isEmpty()) return;

    std::filesystem::path path(fileName.toStdU16String());
    std::vector<std::string> sample;
    sampleFile(path, 60, sample);
    DelimiterAnalyzerPtr analyzer = std::make_shared<DelimiterAnalyzer>(std::move(sample));
    analyzer->analyzeFully();

    if (analyzer->isEmptyFile()) {
        QMessageBox::warning(_parent, "Empty File", QString("Data file %1 was empty. File load aborted.").arg(QString::fromStdU16String(path.u16string())));
    }
    else {
        FieldAnalyzerDialog dialog(analyzer);
        if (dialog.exec() == QDialog::Accepted) {
            InputConversionPtr conv = dialog.results();
            std::vector<ColumnType> userTypeSelection = dialog.outputTypes();
            std::string delim = dialog.delimiter();
            doLoadNewDataFrame(path, conv, globalPrefs, userTypeSelection, delim);
        }
    }
}

// load new DF into workspace - IMPL
void FileController::doLoadNewDataFrame(const std::filesystem::path& path, const InputConversionPtr& conversion, const UserPreferenceListPtr& globalPrefs,
                                        const std::vector<ColumnType>& columnTypes, const std::string& delim) const {
    // we have conversions from end-user here
    if (!_workspace)
        throw std::runtime_error("No workspace loaded");

    _workspace->loadNewDataFrame(path, columnTypes, conversion, delim, globalPrefs);
}

void FileController::handleMessage(Message* msg) {
    if (msg == nullptr) {
        logger->error("PubSub Message was null");
        return;
    }
    switch (msg->id()) {
        case DataFramePrepareDeleteMessage::typeID: {
            const DataFramePrepareDeleteMessage* dm = dynamic_cast<DataFramePrepareDeleteMessage*>(msg);
            if (dm == nullptr) return;
            deleteDataFrameUI(dm->dataFrame());
            break;
        }
        case DataFrameLoadedMessage::typeID: {
            const DataFrameLoadedMessage* dm = dynamic_cast<DataFrameLoadedMessage*>(msg);
            if (dm == nullptr) return;
            addDataFrameUI(dm->dataFrame());
            break;
        }
        case LoadNewDataFrameMessage::typeID: {
            break;
        }
        case DataFrameDeletedMessage::typeID: {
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
            logger->error("DataFrame {} not found in tab container", id);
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

void FileController::addDataFrameUI(const DataFramePtr& dataframe) const {
    // do not use shared_ptr as these go out of scope when this function completes
    // and nothing gets added to tree.
    if (_tree) _tree->addDataFrame(dataframe);

    // nothing to show the frame in - bail before allocating an unparented tab that would leak
    if (_tab == nullptr) return;

    DataFrameTab* dataFrameTab = new DataFrameTab(dataframe->name());
    _tab->addTab(dataFrameTab, dataframe->name().c_str());

    UserPreferencePtr themePtr = _applicationPreferences ? _applicationPreferences->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME) : nullptr;
    ThemePtr theme;
    if (themePtr != nullptr && _config)
        theme = _config->theme(themePtr->value());
    else
        theme = defaultTheme();

    DataFrameQtModel* m = new DataFrameQtModel(dataframe, theme, dataFrameTab);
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
}

void FileController::saveWorkspace() const {
    if (_tab == nullptr || _workspace == nullptr) return;

    std::filesystem::path workspacePath(homeDirectory());
    workspacePath /= DIR_DTP;
    workspacePath /= DIR_WORKSPACE;
    workspacePath /= _workspace->id();
    workspacePath += CONFIG_FILE_EXTENSION;

    // save column widths set by user
    for (int i = 0; i < _tab->count(); ++i) {
        const DataFrameTab* dataFrameTab = dynamic_cast<DataFrameTab*>(_tab->widget(i));
        if (dataFrameTab != nullptr)
            dataFrameTab->saveColumnWidths();
        else
            logger->error("DataFrameTab* cast failed for some reason (widget was not of this class). Tab index was {}. Column widths not saved.", i);
    }

    _workspace->save(workspacePath);
    logger->info("workspace saved: {} ", _workspace->id());
}

}  // namespace dtp
