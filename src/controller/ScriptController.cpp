#include "ScriptController.h"

#include <spdlog/sinks/basic_file_sink.h>

#include "FileController.h"
#include "core/Format.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "model/Script.h"
#include "model/ScriptMessage.h"
#include "qt/ChoosePluginDialog.h"
#include "qt/ErrorDialog.h"
#include "qt/tab/TabUtil.h"
#include "qt/tree/WorkspaceTree.h"
#include "worker/ReportGenerator.h"

#include <QTextBrowser>

namespace dtp {

static auto logger = spdlog::basic_logger_mt("ScriptController", LOG_FILE());

ScriptController::ScriptController(const FileController& files) : _files(files) {
}

void ScriptController::initializeUI(WorkspaceTree* tree, QTabWidget* tabContainer) {
    if (tree == nullptr) throw std::invalid_argument("Workspace tree is null. Application UI not created or corrupted.");
    if (tabContainer == nullptr) throw std::invalid_argument("Tab Container is null. Application UI not created or corrupted.");
    _tree = tree;
    _tab = tabContainer;

    connect(_tree, &WorkspaceTree::generateScriptRequested, this, &ScriptController::generateScript);
}

/**
 * Lets the user choose a script plugin, then publishes the generated script.
 * @param dataFrameId
 * @param language passed to the plugin in the ScriptSpec and kept on the script
 */
void ScriptController::generateScript(const Id& dataFrameId, api::ScriptLanguage language) const {
    assert(_pluginLibrary != nullptr && "Compile time error not setting plugin library");

    const std::vector<api::ScriptPluginInterface*> scripts = _pluginLibrary->pluginsMatching<api::ScriptPluginInterface>();
    if (scripts.empty()) {
        showWarningDialog("Plugins Not Loaded", "No script plugins found", logger);
        return;
    }

    const WorkspacePtr& workspace = _files.workspace();
    if (workspace == nullptr) return;

    const DataFramePtr df = workspace->getDataFrame(dataFrameId);
    if (df == nullptr) {
        logger->error("Could not generate script. Dataframe [{}] not found in workspace [{}]", dataFrameId, workspace->name());
        return;
    }

    // selectedIndex() indexes the vector the dialog was built from
    ChoosePluginDialog dialog(scripts);

    if (dialog.exec() == QDialog::Accepted) {
        const std::optional<std::size_t> index = dialog.selectedIndex();
        if (index) {
            api::ScriptPluginInterface* plugin = scripts[*index];
            TextDocumentPtr doc = std::make_shared<QTextDocument>();
            if (!createScript(plugin, df, language, *doc)) {
                return;
            }

            // publish event so the workspace and tree pick up the script
            ScriptCreatedMessage msg(df, doc);
            PubSub::instance()->publish(msg);
        }
    }

    logger->info("Script requested for dataframe {} ", df->name());
}

/**
 * show script in a read-only QTextBrowser tab. The browser's objectName is the script id.
 * @param dataframe
 * @param script
 */
void ScriptController::showReport(const QString& dataframe, const TextDocumentPtr& script) const {
    if (_tab == nullptr || script == nullptr) return;

    // make sure script only gets one tab, so look for existing tab
    for (int i = 0; i < _tab->count(); i++) {
        const auto* existing = qobject_cast<QTextBrowser*>(_tab->widget(i));
        if (existing && existing->document() == script.get()) {
            _tab->setCurrentIndex(i);
            return;
        }
    }

    // create new tab for new script
    QString title = script->metaInformation(QTextDocument::DocumentTitle);
    if (title.isEmpty()) title = dataframe + ".txt";
    QTextBrowser* browser = new QTextBrowser();

    // the browser does not own the document - the captured pointer keeps it alive until the browser is destroyed
    browser->setDocument(script.get());
    browser->setObjectName(QString::fromStdString(scriptId(script)));
    // set after setDocument - the browser pushes its font to the document as the default font
    browser->setProperty(TAB_KIND_PROPERTY, QString::fromUtf8(TAB_KIND_SCRIPT));
    applyFontPreferences(browser, _files.applicationPreferences());
    connect(browser, &QObject::destroyed, [script] {});
    _tab->addTab(browser, title);
    _tab->setCurrentWidget(browser);
}

bool ScriptController::createScript(api::ScriptPluginInterface* plugin, const DataFramePtr& df, api::ScriptLanguage language, QTextDocument& doc) {
    if (!plugin) return false;

    ReportGenerator gen(df);
    gen.run();

    api::ScriptSpec spec;
    spec.dataframe = QString::fromStdString(df->name());
    spec.filePath = QString::fromStdU16String(df->filePath().u16string());
    spec.language = language;
    if (const DataFrameMetadataPtr meta = df->metadata()) spec.delimiter = QString::fromStdString(meta->delimiter());

    const api::PluginResult result = plugin->createScript(spec, gen.fileReport(), doc);
    if (!result.success) {
        showWarningDialog("Script Not Created", "Script could not be created: " + result.message.toStdString(), logger);
        return false;
    }

    setScriptId(doc, generateId(SCRIPT_ID_PREFIX));
    // so the tree can relink the script to its dataframe when the workspace is reloaded
    setScriptDataFrameId(doc, df->id());
    setScriptLanguage(doc, language);
    return true;
}

void ScriptController::setPluginLibrary(const PluginLibrary* pluginLibrary) {
    if (pluginLibrary)
        _pluginLibrary = pluginLibrary;
    else {
        logger->error("Plugin library is null for ScriptController. This should never happen.");
        throw std::invalid_argument("Plugin library is null for ScriptController. This should never happen.");
    }
}
}  // namespace dtp
