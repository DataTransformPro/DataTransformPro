#ifndef DTP_REPORTCONTROLLER_H
#define DTP_REPORTCONTROLLER_H
#include <QObject>

#include "core/Id.h"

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

   public:
    explicit ReportController(const FileController& files);

    ~ReportController() override = default;

    void initializeUI(WorkspaceTree* t);

    ReportController(const ReportController&) = delete;

    ReportController(ReportController&&) = delete;

    ReportController& operator=(const ReportController&) = delete;

    ReportController& operator=(ReportController&&) = delete;

   public slots:
    void generateReport(const Id& dataFrameId) const;
};

}  // namespace dtp

#endif
