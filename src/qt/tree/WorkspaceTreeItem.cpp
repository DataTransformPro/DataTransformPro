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

TextDocumentPtr WorkspaceTreeItem::report() const {
    return _report;
}

const Id& WorkspaceTreeItem::dataFrameId() const {
    return _dataFrameId;
}

void WorkspaceTreeItem::setWorkspaceData(unsigned nodeId, const Id& objectId) {
    this->setData(0, Qt::UserRole, nodeId);
    _itemObjectId = objectId;
}

void WorkspaceTreeItem::setWorkspaceReport(unsigned nodeId, const Id& dataframeId, const TextDocumentPtr& report) {
    this->setData(0, Qt::UserRole, nodeId);
    _dataFrameId = dataframeId;
    _report = report;
    _itemObjectId = generateId("rp");
}

}  // namespace dtp
