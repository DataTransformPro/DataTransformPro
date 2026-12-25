#include "DataTransformPro.h"

#include <cassert>
#include <QFileDialog>
#include <QFontDatabase>
#include <QMessageBox>

#include "../qt/NumericStatisticsMessage.h"
#include <spdlog/sinks/basic_file_sink.h>
#include "../qt/DataFrameTab.h"
#include "../qt/DataframeStatsCache.h"
#include "../qt/KernelDataMessage.h"
#include "../qt/StringStatisticsMessage.h"
#include "../plugin/PluginLibrary.h"
#include "ui_DataTransformPro.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "math/Math.h"
#include "model/ApplicationConfiguration.h"
#include "model/UserPreferenceList.h"
#include "../qt/CategoryStatisticsMessage.h"
#include "../qt/DateStatisticsMessage.h"
#include "core/Preference.h"
#include "default/DefaultConfiguration.h"
#include "default/DefaultTheme.h"
#include "model/PreferenceUpdatedMessage.h"
#include "model/Report.h"
#include "model/Script.h"
#include "model/ThemeUpdatedMessage.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/PluginDialog.h"
#include "qt/PreferenceDialog.h"
#include "qt/ThemeDialog.h"

#include "../qt/ErrorDialog.h"
#include "qt/LogDialog.h"
#include "qt/stats/PropertyTable.h"
#include "qt/tab/TabUtil.h"
#include "qt/tree/WorkspaceNode.h"

using namespace api;

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataTransformPro", LOG_FILE());

// DTP_VERSION is the project() version in CMakeLists.txt
static constexpr const char* VERSION_TEXT =
    "DataTransformPro\n\nVersion " DTP_VERSION
    "\n\nCopyright \u00A9 2026 Serge Merzliakov\nLicensed under the GNU LGPL v3.0"
    "\n\nThis app uses Qt, licensed under the GNU LGPL v3.0.";

DataTransformPro::DataTransformPro(const std::shared_ptr<QApplication>& application, QWidget* parent)
    : QMainWindow(parent),
      _ui(std::make_unique<Ui::DataTransformPro>()),
      _fileController(this),
      _groupController(_fileController),
      _reportController(_fileController),
      _scriptController(_fileController),
      _app(application),
      _kdePlugin(nullptr) {
    _ui->setupUi(this);
    // macOS style defaults to no scroll buttons and no eliding, so overflowing tabs are clipped off-screen
    _ui->dataTab->setUsesScrollButtons(true);
    _ui->dataTab->setElideMode(Qt::ElideRight);
    // closing a tab only closes its view - selecting the tree item shows it again
    _ui->dataTab->setTabsClosable(true);
    connect(_ui->dataTab, &QTabWidget::tabCloseRequested, this, &DataTransformPro::closeTab);
    assert(_app != nullptr);
    _statsCache = std::make_shared<DataframeStatsCache>();
    _fileController.initializeUI(_ui->workspaceTree, _ui->dataTab);
    _groupController.initializeUI(_ui->workspaceTree);
    _reportController.initializeUI(_ui->workspaceTree, _ui->dataTab);
    _scriptController.initializeUI(_ui->workspaceTree, _ui->dataTab);
    // same flow as File -> Load, including its error dialogs
    connect(_ui->workspaceTree, &WorkspaceTree::loadDataFrameRequested, this, &DataTransformPro::loadFile);
    PubSub::instance()->subscribe(NumericStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(StringStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(CategoryStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(DateStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(ColumnSelectedMessage::typeID, this);
    PubSub::instance()->subscribe(KernelDataMessage::typeID, this);
    PubSub::instance()->subscribe(ThemeUpdatedMessage::typeID, this);
    PubSub::instance()->subscribe(DataFrameDeletedMessage::typeID, this);

    _ui->propertyTable->setColumnCount(2);
    _ui->propertyTable->setColumnWidth(0, 120);
    _ui->propertyTable->setColumnWidth(1, 150);

    setPropertyTableColumnNames(_ui->propertyTable);

    _ui->propertyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    _ui->propertyTable->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    _ui->propertyTable->horizontalHeader()->setStretchLastSection(true);
    _ui->propertyTable->verticalHeader()->hide();
    loadPlugins();
    _reportController.setPluginLibrary(_pluginLibrary.get());
    _scriptController.setPluginLibrary(_pluginLibrary.get());
}

DataTransformPro::~DataTransformPro() {
    PubSub::instance()->unsubscribeAll(this);
}

/**
 * If this fails, app with terminate. Something is very wrong and we need the core plugins for fundamental functionality.
 */
void DataTransformPro::loadPlugins() {
    try {
        _pluginLibrary = std::make_shared<PluginLibrary>();
        if (_pluginLibrary->load()) {
            initializeDensityPlot();
        }
    } catch (std::exception& e) {
        // fatal: called from the constructor before the event loop runs, so let main() report and exit
        logger->error("Exception caught loading plugins: {}", e.what());
        throw std::runtime_error(std::string("Loading plugins failed: ") + e.what());
    } catch (...) {
        logger->error("Unknown exception caught loading plugins");
        throw std::runtime_error(
            "Loading plugins failed with an unexpected error. Confirm the plugin API version in CMakeLists.txt matches the plugin binary versions.");
    }
}

Ui::DataTransformPro* DataTransformPro::getUi() const {
    return _ui.get();
}

const FileController& DataTransformPro::fileController() const {
    return _fileController;
}

void DataTransformPro::initializeDensityPlot() {
    _kdePlugin = _pluginLibrary->plugin<KernelDensityPluginInterface>();
    // the chart widget comes from the same plugin's WidgetPluginInterface, not the KDE interface
    auto* widgetPlugin = _pluginLibrary->pluginAs<KernelDensityPluginInterface, WidgetPluginInterface>();
    if (_kdePlugin && widgetPlugin == nullptr) {
        logger->error("KernelDensityPlugin does not implement WidgetPluginInterface - no chart created");
        _kdePlugin = nullptr;
    }
    if (_kdePlugin) {
        // TODO license check
        // plugin widgets are deleted by ~PluginLibrary (WidgetPluginInterface::destroyWidgets)
        QWidget* chart = widgetPlugin->createWidget();
        chart->setParent(_ui->chartTab);
        _ui->chartTab->layout()->addWidget(chart);

        // colors
        QPalette palette = _ui->propertyTable->palette();
        QColor textColor = palette.color(QPalette::Text);
        _kdePlugin->setPen(textColor);

        logger->info("KernelDensityPlugin loaded and chart created");
    } else {
        logger->error("KernelDensityPlugin not found in plugin library");
    }
}

void DataTransformPro::loadWorkspace() {
    if (_config == nullptr) return;
    std::filesystem::path workspaceDir;
    try {
        workspaceDir /= homeDirectory();
        workspaceDir /= DIR_DTP;
        workspaceDir /= DIR_WORKSPACE;
        const QString fileName = QFileDialog::getOpenFileName(this, "Open Workspace", QString::fromStdString(workspaceDir.string()),
                                                              "All Supported Files (*.wk);;Workspace Files (*.wk)");
        if (!fileName.isEmpty()) {
            const std::filesystem::path path(fileName.toStdString());
            // keep unsaved changes; loadWorkspace() only replaces the current workspace once the new one loaded
            _fileController.saveWorkspace();
            _fileController.loadWorkspace(path, path.stem().string());
            restoreTabs();
            // by id, not path.stem(): a file opened from elsewhere may not be named by id, but is saved as <id>.wk
            _config->setCurrentWorkspace(_fileController.workspace()->id());
        }
    } catch (std::exception& e) {
        showErrorDialog(e, "Loading workspace", workspaceDir.string(), logger);
    } catch (...) {
        showUnexpectedErrorDialog("Loading workspace", workspaceDir.string(), logger);
    }
}

void DataTransformPro::newWorkspace() {
    if (_config == nullptr) {
        logger->error("cannot create new workspace, configuration is null");
        return;
    }
    try {
        // save old workspace (no-op if none is loaded, e.g. after a failed open)
        _fileController.saveWorkspace();

        // clear
        _fileController.removeWorkspace();

        // add new. Current/recent workspaces are stored by id, the .wk file stem written by Workspace::save();
        // setCurrentWorkspace() adds the previous one to the recent list
        _fileController.newWorkspace();
        _config->setCurrentWorkspace(_fileController.workspace()->id());
    } catch (std::exception& e) {
        showErrorDialog(e, "Creating new workspace", "", logger);
    } catch (...) {
        showUnexpectedErrorDialog("Creating new workspace", "Unexpected Error", logger);
    }
}

// open file dialog, analyze data and then alow user to map types etc
void DataTransformPro::loadFile() const {
    if (_config == nullptr) {
        logger->error("cannot load file, configuration is null");
        return;
    }
    try {
        _fileController.loadNewDataFrame(_config->globalPreferences());
    } catch (std::exception& e) {
        showErrorDialog(e, "Creating new dataframe", "creating new dataframe from file", logger);
    } catch (...) {
        showUnexpectedErrorDialog("Creating new dataframe", "Unexpected Error", logger);
    }
}

void DataTransformPro::selectTreeItem() const {
    QList<QTreeWidgetItem*> sel = _ui->workspaceTree->selectedItems();
    if (sel.size() > 0) {
        WorkspaceTreeItem* item = dynamic_cast<WorkspaceTreeItem*>(sel.first());
        if (!item) return;
        const size32 nodeId = item->nodeID();
        if (nodeId == NODE_DATAFRAME || nodeId == NODE_GROUP_DATAFRAME) {
            const QString name = item->text(0);
            _fileController.showDataFrame(name.toStdString());
        }
        if (nodeId == NODE_REPORT) {
            const QString dfName = item->text(0);
            _reportController.showReport(dfName, item->document());
        }
        if (nodeId == NODE_SCRIPT) {
            const QString dfName = item->text(0);
            _scriptController.showReport(dfName, item->document());
        }
    }
}

/**
 * Closes the tab only - the dataframe, report or script stays in the workspace and tree,
 * and selecting its tree item recreates the tab.
 * @param index
 */
void DataTransformPro::closeTab(int index) const {
    QWidget* page = _ui->dataTab->widget(index);
    if (page == nullptr) return;

    // widths are otherwise only saved with the workspace, and the tab is about to go
    if (const DataFrameTab* df = dynamic_cast<DataFrameTab*>(page)) df->saveColumnWidths();
    _ui->dataTab->removeTab(index);
    // report/script documents are owned by the workspace, dataframe models by the tab
    page->deleteLater();
}

/**
 * Reopens the report and script tabs that were open when the workspace was saved. Dataframe tabs
 * are reopened by FileController as each dataframe's load completes.
 */
void DataTransformPro::restoreTabs() const {
    const WorkspacePtr& wk = _fileController.workspace();
    if (wk == nullptr) return;

    const std::vector<TextDocumentPtr> scripts = wk->allScripts();
    for (const WorkspaceTab& tab : _fileController.tabsToRestore()) {
        if (tab.type == WorkspaceTab::REPORT) {
            const TextDocumentPtr report = wk->getReport(tab.id);
            const DataFramePtr df = report != nullptr ? wk->getDataFrame(reportDataFrameId(report)) : nullptr;
            if (df == nullptr) continue;
            _reportController.showReport(QString::fromStdString(df->name()), report);
        } else if (tab.type == WorkspaceTab::SCRIPT) {
            const auto it = std::ranges::find_if(scripts, [&tab](const TextDocumentPtr& s) { return scriptId(s) == tab.id; });
            if (it == scripts.end()) continue;
            const TextDocumentPtr& script = *it;
            const DataFramePtr df = wk->getDataFrame(scriptDataFrameId(script));
            if (df == nullptr) continue;
            _scriptController.showReport(QString::fromStdString(df->name()), script);
        } else {
            continue;
        }
        // showReport() makes the tab it opens the current one
        _fileController.placeRestoredTab(_ui->dataTab->currentWidget());
    }
    _fileController.selectRestoredCurrentTab();
}

void DataTransformPro::selectTab(int sel) const {
    const DataFrameTab* df = dynamic_cast<DataFrameTab*>(_ui->dataTab->widget(sel));
    if (df != nullptr) _fileController.selectDataFrame(df->name());
}

void DataTransformPro::shutdown() const {
    logger->info("closing down...");
    // each save is guarded separately so one failure doesn't skip the other or block quitting
    try {
        _fileController.saveWorkspace();
    } catch (std::exception& e) {
        showErrorDialog(e, "Saving workspace", "Workspace could not be saved", logger);
    } catch (...) {
        showUnexpectedErrorDialog("Saving workspace", "Workspace could not be saved", logger);
    }

    try {
        if (_config != nullptr) _config->save();
    } catch (std::exception& e) {
        showErrorDialog(e, "Saving configuration", "Application configuration or preferences could not be saved", logger);
    } catch (...) {
        showUnexpectedErrorDialog("Saving configuration", "Application configuration or preferences could not be saved", logger);
    }
    _app->quit();
}

void DataTransformPro::loadConfig(const std::string& dir) {
    std::filesystem::path p(dir);
    p /= DIR_DTP;
    if (!exists(p)) createDefaultDirectories(p);  // first run - a failure is fatal, as nothing can be saved
    p /= APP_CONFIG_FILE;
    if (!exists(p)) createDefaultConfiguration(p);
    _config = ApplicationConfiguration::load(p);
    if (_config == nullptr) {
        logger->error("application configuration could not be loaded from {}. Default configuration not created as well.", p.string());
        throw std::runtime_error("application configuration could not be loaded from " + p.string());
    }
    logger->info("application configuration loaded from {}", p.string());

    std::filesystem::path workspaceDir(dir);
    workspaceDir /= DIR_DTP;
    workspaceDir /= DIR_WORKSPACE;

    // workspace files used to be named by workspace name, now by id. Remapping the config is idempotent,
    // so a failed save here is retried on the next startup
    if (_config->remapWorkspaces(Workspace::migrateWorkspaceFiles(workspaceDir))) {
        try {
            _config->save(p);
        } catch (const std::exception& e) {
            logger->error("application configuration not saved after workspace file migration: {}", e.what());
        }
    }
    const std::string& name = _config->currentWorkspace();

    _fileController.setConfiguration(_config);

    std::filesystem::path workspacePath(workspaceDir);
    workspacePath /= name;
    workspacePath += Workspace::FILE_EXTENSION;
    _fileController.setApplicationPreferences(_config->globalPreferences());
    logger->debug("application workspace loaded on startup from: {}", workspacePath.string());
    _fileController.loadWorkspace(workspacePath, name);
    restoreTabs();

    // THEME
    const UserPreferencePtr theme = _config->globalPreferences()->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME);

    if (theme != nullptr)
        updateTheme(theme->value());
    else {
        updateTheme(DEFAULT_THEME_ID);  // default to light
    }
}

/**
 * PUB SUB
 */
void DataTransformPro::handleMessage(Message& msg) {
    switch (msg.id()) {
        case ColumnSelectedMessage::typeID: {
            const ColumnSelectedMessage& dm = dynamic_cast<const ColumnSelectedMessage&>(msg);
            _statsCache->requestStatistics(dm.dataFrame(), dm.column());
            break;
        }

        case NumericStatisticsMessage::typeID: {
            const NumericStatisticsMessage& dm = dynamic_cast<const NumericStatisticsMessage&>(msg);
            NumericStatisticsPtr bs = dm.statistics();
            showPropertyTable(_ui->propertyTable, bs);
            break;
        }
        case StringStatisticsMessage::typeID: {
            const StringStatisticsMessage& dm = dynamic_cast<const StringStatisticsMessage&>(msg);
            StringStatisticsPtr bs = dm.statistics();
            showPropertyTable(_ui->propertyTable, bs);
            clearDensityPlot();
            break;
        }
        case CategoryStatisticsMessage::typeID: {
            const CategoryStatisticsMessage& dm = dynamic_cast<const CategoryStatisticsMessage&>(msg);
            const CategoryStatisticsPtr bs = dm.statistics();
            if (bs == nullptr) return;
            showPropertyTable(_ui->propertyTable, bs);
            clearDensityPlot();
            break;
        }
        case DateStatisticsMessage::typeID: {
            const DateStatisticsMessage& dm = dynamic_cast<const DateStatisticsMessage&>(msg);
            const DateStatisticsPtr bs = dm.statistics();
            showPropertyTable(_ui->propertyTable, bs);
            clearDensityPlot();
            break;
        }
        case KernelDataMessage::typeID: {
            const KernelDataMessage& kde = dynamic_cast<const KernelDataMessage&>(msg);
            updateDensityPlot(kde);
            break;
        }
        case ThemeUpdatedMessage::typeID: {
            const ThemeUpdatedMessage& dm = dynamic_cast<const ThemeUpdatedMessage&>(msg);
            handleUpdatedTheme(dm.theme());
            break;
        }
        case DataFrameDeletedMessage::typeID: {
            const DataFrameDeletedMessage& dm = dynamic_cast<const DataFrameDeletedMessage&>(msg);
            _statsCache->evict(dm.dataFrame());
            break;
        }
    }
}

// lots of preferences handle each one
void DataTransformPro::handleUpdatedTheme(const ThemePtr& theme) const {
    if (theme != nullptr) {
        if (_kdePlugin != nullptr) {
            const QColor c = theme->chartPen();
            _kdePlugin->setPen(c);
        }
    }
}

void DataTransformPro::clearDensityPlot() const {
    // TODO
    if (_kdePlugin) {
        _kdePlugin->clearPlot();
    }
}

void DataTransformPro::updateDensityPlot(const KernelDataMessage& kde) const {
    if (_kdePlugin) {
        _kdePlugin->clearPlot();

        const UserPreferencePtr theme = _config != nullptr ? _config->globalPreferences()->preference(PREF_CAT_DISPLAY, PREF_FIELD_THEME) : nullptr;
        if (theme) {
            const ThemePtr currentTheme = _config->theme(theme->value());
            if (currentTheme) {
                const QColor c = currentTheme->chartPen();
                _kdePlugin->setPen(c);
            } else {
                _kdePlugin->setPen(QColor(140, 140, 140));
            }
        }
        QString title = "<b>Probability Density: </b>";
        title.append(QString::fromStdString(kde.columnName()));

        _kdePlugin->setTitle(title);
        QVector<DensityPoint> data;

        DensityVectorPtr densityVector = kde.curve();
        if (!densityVector) {
            logger->error("densityVector is null, cannot update density plot");
            return;
        }

        data.reserve(densityVector->size());
        for (size_t i = 0; i < densityVector->size(); ++i) {
            DensityPoint point;
            point.x = densityVector->at(i).x;
            point.density = densityVector->at(i).estimate;
            data.append(point);
        }
        _kdePlugin->addData(data);
    }
}

void DataTransformPro::showPreferences() const {
    if (_config == nullptr) return;

    const UserPreferenceListPtr list = _config->globalPreferences();
    if (list == nullptr) {
        // TODO error dialog and possible fix??
        logger->error("No global preferences available in _config object. This is an error");
        return;
    }
    PreferenceDialog dialog(list);

    if (dialog.exec() == QDialog::Accepted) {
        std::vector<UserPreferencePtr> updated = dialog.updatedPreferences();

        PreferenceUpdatedMessage pm(updated);
        PubSub::instance()->publish(pm);

        logger->info("Preferences updated by user");
    }
}

void DataTransformPro::showPlugins() {
    PluginDialog dialog(_pluginLibrary);
    dialog.exec();
}

void DataTransformPro::showLog() {
    LogDialog dialog;
    dialog.exec();
}

void DataTransformPro::showVersion() {
    QMessageBox::about(this, "Version", VERSION_TEXT);
}

void DataTransformPro::showAboutQt() {
    QMessageBox::aboutQt(this);
}

void DataTransformPro::selectTheme() {
    if (_config == nullptr) return;

    auto themes = _config->themes();
    ThemeDialog dialog(themes);
    if (dialog.exec() == QDialog::Accepted) {
        const Id id = dialog.selectedThemeId();
        if (id != NO_ID) {
            _config->globalPreferences()->updatePreference(PREF_CAT_DISPLAY, PREF_FIELD_THEME, id);
            updateTheme(id);
        }
    }
}

void DataTransformPro::loadStyleSheet(const std::string& resourcePath) const {
    QFile styleSheetFile(resourcePath.c_str());
    if (styleSheetFile.open(QFile::ReadOnly | QFile::Text)) {
        const QString styleSheet = QString::fromUtf8(styleSheetFile.readAll());

        // 2. Set the application-wide style sheet
        _app->setStyleSheet(styleSheet);
        // QLineEdit family comes from the platform fixed font (ai/ui_standard.md); the qss sets only its size
        QApplication::setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont), "QLineEdit");
        styleSheetFile.close();
        logger->debug("Stylesheet loaded from {}", resourcePath);
    } else {
        logger->error("Failed to load stylesheet from {}", resourcePath);
    }
}

void DataTransformPro::updateTheme(const Id& themeId) const {
    if (_config == nullptr) return;

    const ThemePtr currentTheme = _config->theme(themeId);
    if (currentTheme == nullptr) {
        logger->error("Failed to load theme with id {}", themeId);
        return;
    }
    loadStyleSheet(currentTheme->stylesheet());

    ThemeUpdatedMessage m(currentTheme);
    PubSub::instance()->publish(m);
}

}  // namespace dtp
