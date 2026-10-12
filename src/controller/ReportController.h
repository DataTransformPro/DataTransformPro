#ifndef DTP_REPORTCONTROLLER_H
#define DTP_REPORTCONTROLLER_H

#include "core/Id.h"
#include "model/ReportCreatedMessage.h"
#include "model/dataframe/DataFrame.h"
#include "plugin/PluginLibrary.h"
#include <QObject>
#include <QTabWidget>

namespace dtp {

class FileController;
class WorkspaceTree;

/**
 * Handles report requests from the WorkspaceTree. The workspace is always read from
 * FileController, which owns it.
 */
class ReportController : public QObject {
    Q_OBJECT
    const FileController& _files;
    WorkspaceTree* _tree = nullptr;
    QTabWidget* _tab = nullptr;
    PluginLibraryPtr _pluginLibrary;

   public:
    explicit ReportController(const FileController& files);

    ~ReportController() override = default;

    void initializeUI(WorkspaceTree* t, QTabWidget* tabContainer);

    void showReport(const QString& dataframe, const Id& dataFrameId, const TextDocumentPtr& report) const;

    ReportController(const ReportController&) = delete;

    ReportController(ReportController&&) = delete;

    ReportController& operator=(const ReportController&) = delete;

    ReportController& operator=(ReportController&&) = delete;

    void setPluginLibrary(PluginLibraryPtr pluginLibrary);

   public slots:
    void generateReport(const Id& dataFrameId) const;

private:
    static void createReport(api::ReportPluginInterface* plugin, const DataFramePtr& df, QTextDocument& doc);
};

}  // namespace dtp

#endif
