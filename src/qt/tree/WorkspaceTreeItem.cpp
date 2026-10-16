#include "WorkspaceTreeItem.h"

#include "model/ReportCreatedMessage.h"

namespace dtp {

WorkspaceTreeItem::WorkspaceTreeItem(const QTreeWidgetItem& other) : QTreeWidgetItem(other) {
}

void WorkspaceTreeItem::disableDrag() {
    Qt::ItemFlags currentFlags = flags();
    currentFlags &= ~Qt::ItemIsDragEnabled;
    setFlags(currentFlags);
}

WorkspaceTreeData WorkspaceTreeItem::workSpaceData() const {
    WorkspaceTreeData d;
    d.nodeId = data(0, Qt::UserRole).toUInt();
    d.itemObjectId = _itemObjectId;
    return d;
}

size32 WorkspaceTreeItem::nodeID() const {
    return workSpaceData().nodeId;
}

TextDocumentPtr WorkspaceTreeItem::document() const {
    return _document;
}

const Id& WorkspaceTreeItem::dataFrameId() const {
    return _dataFrameId;
}

void WorkspaceTreeItem::setWorkspaceData(size32 nodeId, const Id& objectId) {
    setData(0, Qt::UserRole, nodeId);
    _itemObjectId = objectId;
}

void WorkspaceTreeItem::setWorkspaceDocument(size32 nodeId, const Id& dataframeId, const TextDocumentPtr& report) {
    setData(0, Qt::UserRole, nodeId);
    _dataFrameId = dataframeId;
    _document = report;
    _itemObjectId = generateId("rp");
}

}  // namespace dtp
