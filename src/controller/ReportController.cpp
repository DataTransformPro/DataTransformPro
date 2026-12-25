#include "ReportController.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "FileController.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "model/ReportCreatedMessage.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/ErrorDialog.h"
#include "qt/algorithm/QtHash.h"
#include "qt/tab/TabUtil.h"
#include "qt/tree/WorkspaceTree.h"
#include "worker/ReportGenerator.h"

#include <QTextBrowser>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ReportController", LOG_FILE());

ReportController::ReportController(const FileController& files) : _files(files) {
}

void ReportController::initializeUI(WorkspaceTree* tree, QTabWidget* tabContainer) {
    if (tree == nullptr) throw std::invalid_argument("Workspace tree is null. Application UI not created or corrupted.");
    if (tabContainer == nullptr) throw std::invalid_argument("Tab Container is null. Application UI not created or corrupted.");
    _tree = tree;
    _tab = tabContainer;

    connect(_tree, &WorkspaceTree::generateReportRequested, this, &ReportController::generateReport);
}

/**
 *
 * @param dataFrameId
 */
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
 * show report in a read-only QTextBrowser tab. The browser's objectName is the report id.
 * @param dataframe
 * @param report
 */
void ReportController::showReport(const QString& dataframe, const TextDocumentPtr& report) const {
    if (_tab == nullptr || report == nullptr) return;

    // make sure report only gets one tab, so look for existing tab
    const QString tabId = QString::fromStdString(reportId(report));
    for (int i = 0; i < _tab->count(); i++) {
        if (_tab->widget(i)->objectName() == tabId) {
            _tab->setCurrentIndex(i);
            return;
        }
    }

    // create new tab for new report
    // renamed reports keep their title
    QString title = report->metaInformation(QTextDocument::DocumentTitle);
    if (title.isEmpty()) title = "Report: " + dataframe;
    QTextBrowser* browser = new QTextBrowser();

    browser->setObjectName(tabId);
    // the browser does not own the document - the captured pointer keeps it alive until the browser is destroyed
    browser->setDocument(report.get());
    // set after setDocument - the browser pushes its font to the document as the default font
    browser->setProperty(TAB_KIND_PROPERTY, QString::fromUtf8(TAB_KIND_REPORT));
    applyFontPreferences(browser, _files.applicationPreferences());
    connect(browser, &QObject::destroyed, [report] {});
    _tab->addTab(browser, title);
    _tab->setCurrentWidget(browser);
}

void ReportController::createReport(api::ReportPluginInterface* plugin, const DataFramePtr& df, QTextDocument& doc) {
    if (!plugin) return;

    ReportGenerator gen(df);
    const SingleReportPtr rep = gen.run();

    plugin->createReport(gen.fileReport(), doc);

    // give report a unique id
    setReportId(doc, rep->id());
    // so the tree can relink the report to its dataframe when the workspace is reloaded
    setReportDataFrameId(doc, df->id());
}

void ReportController::setPluginLibrary(const PluginLibrary* pluginLibrary) {
    if (pluginLibrary)
        _pluginLibrary = pluginLibrary;
    else {
        logger->error("Plugin library is null for ReportController. This should never happen.");
        throw std::invalid_argument("Plugin library is null for ReportController. This should never happen.");
    }
}
}  // namespace dtp
