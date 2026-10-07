#include "ReportController.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "FileController.h"
#include "io/Directory.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/ErrorDialog.h"
#include "qt/tree/WorkspaceTree.h"

#include <iostream>
#include <ui_ChoosePluginDialog.h>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ReportController", LOG_FILE());

ReportController::ReportController(const FileController& files) : _files(files) {
}

void ReportController::initializeUI(WorkspaceTree* t) {
    if (t == nullptr) throw std::invalid_argument("Workspace tree is null. Application UI not created or corrupted.");
    _tree = t;

    connect(_tree, &WorkspaceTree::generateReportRequested, this, &ReportController::generateReport);
}

void ReportController::generateReport(const Id& dataFrameId) const {
    assert (_pluginLibrary != nullptr && "Compile time error not setting plugin library");

    const std::vector<api::ReportPluginInterface*> reports = _pluginLibrary->pluginsMatching<api::ReportPluginInterface>();
    if (reports.empty()) {
        showWarningDialog("Plugins Not Loaded","No report plugins found", logger);
    }

    const WorkspacePtr& workspace = _files.workspace();
    if (workspace == nullptr) return;

    const DataFramePtr df = workspace->getDataFrame(dataFrameId);
    if (df == nullptr) {
        logger->error("Could not generate report. Dataframe [{}] not found in workspace [{}]", dataFrameId, workspace->name());
        return;
    }

    const std::vector<api::ReportPluginInterface*> reportPlugins  = _pluginLibrary->pluginsMatching<api::ReportPluginInterface>();

    ChoosePluginDialog dialog(reportPlugins);

    if (dialog.exec() == QDialog::Accepted) {
        const std::optional<std::size_t> index = dialog.selectedIndex();
        if (index) {
            api::ReportPluginInterface* plugin = reports[*index];
            QTextDocument* doc  = new QTextDocument();
            //plugin->createReport( ,doc);

        }
    }

    // TODO integrate the report plugin (api::ReportPluginInterface) and add the result with _tree->addReport()
    logger->info("Report requested for dataframe {} - report generation not yet integrated", df->name());
}


void ReportController::setPluginLibrary(PluginLibraryPtr pluginLibrary) {
    if(pluginLibrary)
        _pluginLibrary = pluginLibrary;
    else {
        logger->error("Plugin library is null for ReportController. This should never happen.");
        throw std::invalid_argument("Plugin library is null for ReportController. This should never happen.");
    }
}
}  // namespace dtp
