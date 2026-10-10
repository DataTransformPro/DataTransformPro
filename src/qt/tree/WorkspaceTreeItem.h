#ifndef DTP_WORKSPACETREEITEM_H
#define DTP_WORKSPACETREEITEM_H
#include <QTreeWidgetItem>

#include "core/Id.h"
#include "model/ReportCreatedMessage.h"

namespace dtp {

struct WorkspaceTreeData {
    unsigned nodeId;
    Id itemObjectId;
    std::string name;
};

/**
 * stores more data per node
 */
class WorkspaceTreeItem : public QTreeWidgetItem {
    Id _itemObjectId;
    Id _dataFrameId;  // reports only: the dataframe the report was generated from
    TextDocumentPtr _report;

   public:
    WorkspaceTreeItem() = default;

    // forward every other QTreeWidgetItem constructor as-is - explicitly declaring
    // WorkspaceTreeItem(const QTreeWidgetItem&) below hides the inherited copy-constructor
    // signature, so it stays explicit rather than silently becoming a converting constructor.
    using QTreeWidgetItem::QTreeWidgetItem;

    explicit WorkspaceTreeItem(const QTreeWidgetItem& other);

    ~WorkspaceTreeItem() override = default;

    WorkspaceTreeData workSpaceData() const;

    void disableDrag();

    TextDocumentPtr report() const;

    const Id& dataFrameId() const;

    size32 nodeID() const;

    void setWorkspaceData(size32 nodeId, const Id& objectId);

    void setWorkspaceReport(size32 nodeId, const Id& dataframeId, const TextDocumentPtr& report);

    WorkspaceTreeItem(const WorkspaceTreeItem&) = delete;

    WorkspaceTreeItem(WorkspaceTreeItem&&) = delete;

    WorkspaceTreeItem& operator=(const WorkspaceTreeItem&) = delete;

    WorkspaceTreeItem& operator=(WorkspaceTreeItem&&) = delete;
};

typedef WorkspaceTreeItem* WorkspaceTreeItemRawPtr;

}  // namespace dtp

#endif
