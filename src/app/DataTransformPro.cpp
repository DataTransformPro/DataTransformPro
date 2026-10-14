#include "DataTransformPro.h"

#include <cassert>
#include <QFileDialog>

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
#include "model/DefaultTheme.h"
#include "model/PreferenceUpdatedMessage.h"
#include "model/ThemeUpdatedMessage.h"
#include "qt/PluginDialog.h"
#include "qt/PreferenceDialog.h"
#include "qt/ThemeDialog.h"

#include "../qt/ErrorDialog.h"
#include "qt/tab/TabUtil.h"
#include "qt/tree/WorkspaceNode.h"

#include <iostream>

using namespace api;

namespace dtp {

static auto logger = spdlog::basic_logger_mt("DataTransformPro", LOG_FILE());

DataTransformPro::DataTransformPro(const std::shared_ptr<QApplication>& application, QWidget* parent)
    : QMainWindow(parent), _ui(std::make_unique<Ui::DataTransformPro>()), _fileController(this), _groupController(_fileController), _reportController(_fileController), _app(application), _kdePlugin(nullptr) {
    _ui->setupUi(this);
    // macOS style defaults to no scroll buttons and no eliding, so overflowing tabs are clipped off-screen
    _ui->dataTab->setUsesScrollButtons(true);
    _ui->dataTab->setElideMode(Qt::ElideRight);
    assert(_app != nullptr);
    _statsCache = std::make_shared<DataframeStatsCache>();
    _fileController.initializeUI(_ui->workspaceTree, _ui->dataTab);
    _groupController.initializeUI(_ui->workspaceTree);
    _reportController.initializeUI(_ui->workspaceTree, _ui->dataTab);
    // same flow as File -> Load, including its error dialogs
    connect(_ui->workspaceTree, &WorkspaceTree::loadDataFrameRequested, this, &DataTransformPro::loadFile);
    PubSub::instance()->subscribe(NumericStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(StringStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(CategoryStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(DateStatisticsMessage::typeID, this);
    PubSub::instance()->subscribe(ColumnSelectedMessage::typeID, this);
    PubSub::instance()->subscribe(KernelDataMessage::typeID, this);
    PubSub::instance()->subscribe(ThemeUpdatedMessage::typeID, this);

    _ui->propertyTable->setColumnCount(2);
    _ui->propertyTable->setColumnWidth(0, 120);
    _ui->propertyTable->setColumnWidth(1, 150);

    setPropertyTableColumnNames();

    _ui->propertyTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    _ui->propertyTable->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    _ui->propertyTable->horizontalHeader()->setStretchLastSection(true);
    _ui->propertyTable->verticalHeader()->hide();
    loadPlugins();
    _reportController.setPluginLibrary(_pluginLibrary);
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
        throw std::runtime_error("Loading plugins failed with an unexpected error. Confirm the plugin API version in CMakeLists.txt matches the plugin binary versions.");
    }
}

Ui::DataTransformPro* DataTransformPro::getUi() const {
    return _ui.get();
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

void DataTransformPro::setPropertyTableColumnNames() const {
    QStringList headers;
    headers << "Column Property" << "Value";
    _ui->propertyTable->setHorizontalHeaderLabels(headers);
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
            _fileController.removeWorkspace();
            _fileController.loadWorkspace(path, path.stem());
            _config->setCurrentWorkspace(path.stem());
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
        // save old workspace
        _fileController.saveWorkspace();
        const Id oldWorkspaceId = _fileController.workspace()->id();
        _config->addRecentWorkspace(oldWorkspaceId);

        // clear
        _fileController.removeWorkspace();

        // add new
        _fileController.newWorkspace();
        const std::string newWorkspaceName = _fileController.workspace()->name();
        _config->setCurrentWorkspace(newWorkspaceName);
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
        if (!item)
            return;
        const size32 nodeId = item->nodeID();
        if (nodeId == NODE_DATAFRAME || nodeId == NODE_GROUP_DATAFRAME) {
            const QString name = item->text(0);
            selectTabByName(_ui->dataTab, name.toStdString());
        }
        if (nodeId == NODE_REPORT) {
            const QString dfName = item->text(0);
            _reportController.showReport(dfName, item->dataFrameId(), item->report());
        }
    }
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
    p /= APP_CONFIG_FILE;
    _config = ApplicationConfiguration::load(p);
    if (_config == nullptr) {
        logger->error("application configuration could not be loaded from {}. Default configuration not created as well.", p.string());
        throw std::runtime_error("application configuration could not be loaded from " + p.string());
    }
    logger->info("application configuration loaded from {}", p.string());
    const std::string& name = _config->currentWorkspace();

    _fileController.setConfiguration(_config);

    std::filesystem::path workspacePath(dir);
    workspacePath /= DIR_DTP;
    workspacePath /= DIR_WORKSPACE;
    workspacePath /= name;
    workspacePath += Workspace::FILE_EXTENSION;
    _fileController.setApplicationPreferences(_config->globalPreferences());
    logger->debug("application workspace loaded on startup from: {}", workspacePath.string());
    _fileController.loadWorkspace(workspacePath, name);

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
void DataTransformPro::handleMessage(Message* msg) {
    if (msg == nullptr) {
        logger->error("PubSubMessage was null");
        return;
    }
    switch (msg->id()) {
        case ColumnSelectedMessage::typeID: {
            const ColumnSelectedMessage* dm = dynamic_cast<ColumnSelectedMessage*>(msg);
            if (dm == nullptr) return;
            _statsCache->getStatistics(dm->dataFrame(), dm->column());
            break;
        }

        case NumericStatisticsMessage::typeID: {
            const NumericStatisticsMessage* dm = dynamic_cast<NumericStatisticsMessage*>(msg);
            if (dm == nullptr) return;
            NumericStatisticsPtr bs = dm->statistics();
            updatePropertyTable(bs);
            break;
        }
        case StringStatisticsMessage::typeID: {
            const StringStatisticsMessage* dm = dynamic_cast<StringStatisticsMessage*>(msg);
            if (dm == nullptr) return;
            StringStatisticsPtr bs = dm->statistics();
            updatePropertyTable(bs);
            clearDensityPlot();
            break;
        }
        case CategoryStatisticsMessage::typeID: {
            const CategoryStatisticsMessage* dm = dynamic_cast<CategoryStatisticsMessage*>(msg);
            if (dm == nullptr) return;
            const CategoryStatisticsPtr bs = dm->statistics();
            if (bs == nullptr) return;
            updatePropertyTable(bs);
            clearDensityPlot();
            break;
        }
        case DateStatisticsMessage::typeID: {
            const DateStatisticsMessage* dm = dynamic_cast<DateStatisticsMessage*>(msg);
            if (dm == nullptr) return;
            const DateStatisticsPtr bs = dm->statistics();
            updatePropertyTable(bs);
            clearDensityPlot();
            break;
        }
        case KernelDataMessage::typeID: {
            const KernelDataMessage* kde = dynamic_cast<KernelDataMessage*>(msg);
            if (kde == nullptr) return;
            updateDensityPlot(kde);
            break;
        }
        case ThemeUpdatedMessage::typeID: {
            const ThemeUpdatedMessage* dm = dynamic_cast<ThemeUpdatedMessage*>(msg);
            if (dm == nullptr) return;
            handleUpdatedTheme(dm->theme());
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

// stats->n is 0 for an empty (eg. header-only) column - naCount/n would otherwise be a floating
// point division by zero, silently displaying "nan%" in the property table instead of a sensible value
static double naPercentage(size32 naCount, size32 n) {
    if (n == 0) return 0.0;
    return roundTo((static_cast<double>(naCount) / n) * 100.0);
}

QTableWidget* DataTransformPro::beginPropertyTable(const std::string& columnName, size32 column, size32 n, size32 totalRows, size32& row) const {
    QTableWidget* table = _ui->propertyTable;
    table->clear();
    setPropertyTableColumnNames();
    table->setRowCount(totalRows);

    row = 0;
    std::string columnDetails = columnName + " [" + std::to_string(column) + "]";
    row = addPropertyRow(std::string("Column"), columnDetails, row, table);
    row = addIntegerPropertyRow(std::string("Rows"), n, row, table);
    return table;
}

size32 DataTransformPro::addMissingValueRows(QTableWidget* table, size32 row, size32 naCount, size32 n) {
    row = addIntegerPropertyRow(std::string("Missing (NA)"), naCount, row, table);
    const double pct = naPercentage(naCount, n);
    return addDoublePropertyRow(std::string("Missing (NA) %"), pct, row, table);
}

void DataTransformPro::updatePropertyTable(const NumericStatisticsPtr& stats) const {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    size32 row = 0;
    QTableWidget* table = beginPropertyTable(stats->columnName, stats->column, stats->n, stats->summaryRowCount() + 2, row);

    row = addDoublePropertyRow(std::string("Minimum"), stats->min, row, table);
    row = addDoublePropertyRow(std::string("Maximum"), stats->max, row, table);
    row = addDoublePropertyRow(std::string("Mean"), stats->mean, row, table);
    row = addDoublePropertyRow(std::string("Median"), stats->median, row, table);
    row = addDoublePropertyRow(std::string("Sum"), stats->sum, row, table);
    addMissingValueRows(table, row, stats->naCount, stats->n);
}

void DataTransformPro::updatePropertyTable(const StringStatisticsPtr& stats) const {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    size32 row = 0;
    QTableWidget* table = beginPropertyTable(stats->columnName, stats->column, stats->n, stats->summaryRowCount() + 3, row);

    row = addIntegerPropertyRow(std::string("Shortest Length"), stats->shortest, row, table);
    row = addIntegerPropertyRow(std::string("Longest Length"), stats->longest, row, table);
    row = addIntegerPropertyRow(std::string("Empty Values"), stats->emptyCount, row, table);
    row = addMissingValueRows(table, row, stats->naCount, stats->n);

    // COMMON VALUES font
    QFont titleFont = QFont(table->font());
    titleFont.setBold(true);
    row = addPropertyHeaderRow(std::string("Common Values"), std::string("Count"), row, table, titleFont);

    for (const CountedItem<std::string>& top : stats->commonValues) {
        row = addIntegerPropertyRow(top.value, top.count.value(), row, table);
    }
}

void DataTransformPro::updatePropertyTable(const DateStatisticsPtr& stats) const {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    size32 row = 0;
    QTableWidget* table = beginPropertyTable(stats->columnName, stats->column, stats->n, stats->summaryRowCount() + 2, row);

    row = addPropertyRow(QString("Oldest Date"), QLocale().toString(stats->oldestDate), row, table);
    row = addPropertyRow(QString("Newest Date"), QLocale().toString(stats->newestDate), row, table);
    addMissingValueRows(table, row, stats->naCount, stats->n);
}

void DataTransformPro::updatePropertyTable(const CategoryStatisticsPtr& stats) const {
    if (!stats) {
        logger->error("stats is null, cannot update property table");
        return;
    }
    size32 row = 0;
    QTableWidget* table = beginPropertyTable(stats->columnName, stats->column, stats->n, stats->summaryRowCount() + 2, row);

    const std::vector<std::string>& labels = stats->labels;

    row = addIntegerPropertyRow(std::string("Categories"), labels.size(), row, table);

    // show counts for all categories
    const std::vector<size32>& counts = stats->labelCounts;
    const std::vector<double>& percent = stats->labelPercentages;

    if (labels.size() == counts.size() && labels.size() == percent.size()) {
        size32 i = 0;
        for (const std::string& label : labels) {
            QString display = QString::number(counts[i]) + " (" + QString::number(percent[i]) + "%)";
            row = addPropertyRow(QString::fromStdString("label: " + label), display, row, table);
            i++;
        }

        addMissingValueRows(table, row, stats->naCount, stats->n);
    } else {
        logger->error("CategoryStatistics::labelCounts and labelPercentages are not the same size");
    }
}

size32 DataTransformPro::addPropertyHeaderRow(const std::string& name, const std::string& value, size32 row, QTableWidget* table, const QFont& font) {
    auto item = new QTableWidgetItem(QString::fromStdString(name));
    item->setFont(font);
    item->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, 0, item);

    auto valueItem = new QTableWidgetItem(QString::fromStdString(value));
    valueItem->setFont(font);
    valueItem->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, 1, valueItem);

    return row + 1;
}

/**
 * @return incremented row
 */
size32 DataTransformPro::addPropertyRow(const QString& name, const QString& value, size32 row, QTableWidget* table) {
    QTableWidgetItem* nameItem = new QTableWidgetItem(name);
    nameItem->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, 0, nameItem);

    QTableWidgetItem* valueItem = new QTableWidgetItem(value);
    valueItem->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, 1, valueItem);

    return row + 1;
}

size32 DataTransformPro::addPropertyRow(const std::string& name, const std::string& value, size32 row, QTableWidget* table) {
    QString nameItem = QString::fromStdString(name);
    QString valueItem = QString::fromStdString(value);
    return addPropertyRow(nameItem, valueItem, row, table);
}

size32 DataTransformPro::addIntegerPropertyRow(const std::string& name, size32 value, size32 row, QTableWidget* table) {
    QString nameItem = QString::fromStdString(name);
    QString valueItem = QLocale().toString(value);
    return addPropertyRow(nameItem, valueItem, row, table);
}

size32 DataTransformPro::addDoublePropertyRow(const std::string& name, double value, size32 row, QTableWidget* table) {
    QString nameItem = QString::fromStdString(name);
    QString valueItem = QLocale().toString(value);
    return addPropertyRow(nameItem, valueItem, row, table);
}

void DataTransformPro::clearDensityPlot() const {
    // TODO
    if (_kdePlugin) {
        _kdePlugin->clearPlot();
    }
}

void DataTransformPro::updateDensityPlot(const KernelDataMessage* kde) const {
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
        title.append(QString::fromStdString(kde->columnName()));

        _kdePlugin->setTitle(title);
        QVector<DensityPoint> data;

        DensityVectorPtr densityVector = kde->curve();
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
        const QString styleSheet = QLatin1String(styleSheetFile.readAll());

        // 2. Set the application-wide style sheet
        _app->setStyleSheet(styleSheet);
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
