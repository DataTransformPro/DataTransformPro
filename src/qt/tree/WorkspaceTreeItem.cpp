#include "WorkspaceTreeItem.h"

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

void WorkspaceTreeItem::setWorkspaceData(unsigned nodeId, const Id& objectId) {
    this->setData(0, Qt::UserRole, nodeId);
    _itemObjectId = objectId;
}

void WorkspaceTreeItem::setWorkspaceReport(unsigned nodeId, const SingleReportPtr& report) {
    this->setData(0, Qt::UserRole, nodeId);
    this->setData(1, Qt::UserRole, QVariant::fromValue(report));
    _itemObjectId = report->id();
}

SingleReportPtr WorkspaceTreeItem::workSpaceReport() const {
    return data(1, Qt::UserRole).value<SingleReportPtr>();
}

}  // namespace dtp
