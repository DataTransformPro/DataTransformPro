#include "ReportController.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "FileController.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "model/ReportCreatedMessage.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/DataFrameTab.h"
#include "qt/ErrorDialog.h"
#include "qt/algorithm/QtHash.h"
#include "qt/tab/TabUtil.h"
#include "qt/tree/WorkspaceTree.h"
#include "worker/ReportGenerator.h"

#include <iostream>
#include <ui_ChoosePluginDialog.h>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ReportController", LOG_FILE());

ReportController::ReportController(const FileController& files) : _files(files) {
}

namespace {
const char* REPORT_ID = "id";
}

void ReportController::initializeUI(WorkspaceTree* tree, QTabWidget* tabContainer) {
    if (tree == nullptr) throw std::invalid_argument("Workspace tree is null. Application UI not created or corrupted.");
    if (tabContainer == nullptr) throw std::invalid_argument("Tab Container is null. Application UI not created or corrupted.");
    _tree = tree;
    _tab = tabContainer;

    connect(_tree, &WorkspaceTree::generateReportRequested, this, &ReportController::generateReport);
}

void ReportController::generateReport(const Id& dataFrameId) const {
    assert(_pluginLibrary != nullptr && "Compile time error not setting plugin library");

    const std::vector<api::ReportPluginInterface*> reports = _pluginLibrary->pluginsMatching<api::ReportPluginInterface>();
    if (reports.empty()) {
        showWarningDialog("Plugins Not Loaded", "No report plugins found", logger);
        return;
    }

    const WorkspacePtr& workspace = _files.workspace();
    if (workspace == nullptr) return;

    const DataFramePtr df = workspace->getDataFrame(dataFrameId);
    if (df == nullptr) {
        logger->error("Could not generate report. Dataframe [{}] not found in workspace [{}]", dataFrameId, workspace->name());
        return;
    }

    // selectedIndex() indexes the vector the dialog was built from
    ChoosePluginDialog dialog(reports);

    if (dialog.exec() == QDialog::Accepted) {
        const std::optional<std::size_t> index = dialog.selectedIndex();
        if (index) {
            api::ReportPluginInterface* plugin = reports[*index];
            TextDocumentPtr doc = std::make_shared<QTextDocument>();
            createReport(plugin, df, *doc);

            // publish event and show the report
            ReportCreatedMessage msg(df, doc);
            PubSub::instance()->publish(msg);
        }
    }

    logger->info("Report requested for dataframe {} ", df->name());
}

/**
 * show report in DataFrameTab tab
 * @param dataFrameId
 * @param report
 */
void ReportController::showReport(const Id& dataFrameId, const TextDocumentPtr& report) const {
    // make sure report only gets one tab, so look for existing tab
    const std::string tabId = report->property(REPORT_ID).toString().toStdString();
    const DataFrameTab* found = findTabById(_tab, tabId);
    if (found)
        selectTabById(_tab, tabId);
    else {
        // create new tab for new report
        DataFrameTab* dataFrameTab = new DataFrameTab("Report: " + dataFrameId);
        _tab->addTab(dataFrameTab, dataFrameId.c_str());
        _tab->setCurrentWidget(dataFrameTab);
    }
}

void ReportController::createReport(api::ReportPluginInterface* plugin, const DataFramePtr& df, QTextDocument& doc) {
    if (!plugin) return;

    ReportGenerator gen(df);
    SingleReportPtr rep = gen.run();
    const api::FileReport fd;

    plugin->createReport(fd, doc);

    // give report a unique id
    doc.setProperty(REPORT_ID, QString::fromStdString(rep->id()));
}

void ReportController::setPluginLibrary(PluginLibraryPtr pluginLibrary) {
    if (pluginLibrary)
        _pluginLibrary = pluginLibrary;
    else {
        logger->error("Plugin library is null for ReportController. This should never happen.");
        throw std::invalid_argument("Plugin library is null for ReportController. This should never happen.");
    }
}
}  // namespace dtp
