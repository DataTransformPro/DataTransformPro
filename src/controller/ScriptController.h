#ifndef DTP_SCRIPTCONTROLLER_H
#define DTP_SCRIPTCONTROLLER_H
#include "core/Id.h"
#include "model/Report.h"
#include "model/dataframe/DataFrame.h"
#include "plugin/PluginLibrary.h"

#include <QObject>
#include <QTabWidget>

namespace dtp {

class FileController;
class WorkspaceTree;

/**
 * Handles script requests from the WorkspaceTree. The workspace is always read from
 * FileController, which owns it.
 */
class ScriptController : public QObject {
    Q_OBJECT
    const FileController& _files;
    WorkspaceTree* _tree = nullptr;
    QTabWidget* _tab = nullptr;
    // not owned (DataTransformPro owns it) - only used while handling a request, never on destruction
    const PluginLibrary* _pluginLibrary = nullptr;

   public:
    explicit ScriptController(const FileController& files);

    ~ScriptController() override = default;

    void initializeUI(WorkspaceTree* t, QTabWidget* tabContainer);

    void showReport(const QString& dataframe, const TextDocumentPtr& script) const;

    ScriptController(const ScriptController&) = delete;

    ScriptController(ScriptController&&) = delete;

    ScriptController& operator=(const ScriptController&) = delete;

    ScriptController& operator=(ScriptController&&) = delete;

    // pluginLibrary must stay alive while this controller handles requests; throws std::invalid_argument if null
    void setPluginLibrary(const PluginLibrary* pluginLibrary);

   public slots:
    void generateScript(const dtp::Id& dataFrameId, api::ScriptLanguage language) const;

   private:
    // false (and logged) if the plugin failed to create the script
    static bool createScript(api::ScriptPluginInterface* plugin, const DataFramePtr& df, api::ScriptLanguage language, QTextDocument& doc);
};

}  // namespace dtp
#endif
