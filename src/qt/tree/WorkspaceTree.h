#ifndef DTP_CUSTOMTREEWIDGET_H
#define DTP_CUSTOMTREEWIDGET_H
#include <QDropEvent>
#include <QMenu>
#include <QTreeWidget>

#include <memory>

#include "WorkspaceTreeItem.h"
#include "core/ISubscriber.h"
#include "model/FileGroup.h"
#include "model/Workspace.h"

namespace dtp {

/**
 * View of the workspace. Builds and removes nodes, handles drag/drop and inline editing
 * mechanics, and turns user actions into signals carrying object ids. It never changes the
 * model - the controllers (FileController, GroupController, ReportController) connect to the
 * signals, update the model and call back into the view-only methods here.
 */
class WorkspaceTree : public QTreeWidget, public ISubscriber {
    Q_OBJECT

    WorkspaceTreeItemRawPtr _root = nullptr;
    WorkspaceTreeItemRawPtr _dataFrames = nullptr;
    WorkspaceTreeItemRawPtr _groups = nullptr;
    WorkspaceTreeItemRawPtr _reports = nullptr;
    WorkspaceTreeItemRawPtr _transforms = nullptr;
    // item currently open in the inline editor (workspace or group), null when not editing
    WorkspaceTreeItemRawPtr _editing = nullptr;

   public:
    explicit WorkspaceTree(QWidget* parent = nullptr);

    ~WorkspaceTree() override;

    void handleMessage(Message* msg) override;

    // populates the workspace name and its groups - the workspace is not retained
    void setWorkspace(const WorkspacePtr& w);

    void removeWorkspace() const;

    WorkspaceTreeItemRawPtr rootItem() const {
        return _root;
    }

    WorkspaceTreeItemRawPtr dataFramesItem() const {
        return _dataFrames;
    }

    WorkspaceTreeItemRawPtr groupsItem() const {
        return _groups;
    }

    WorkspaceTreeItemRawPtr reportsItem() const {
        return _reports;
    }

    WorkspaceTreeItemRawPtr transformsItem() const {
        return _transforms;
    }

    void addGroup(const FileGroupPtr& newGroup, bool edit);

    void addDataFrame(const DataFramePtr& newDataFrame) const;

    void addReport(const SingleReportPtr& report) const;

    static void addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode);

    void addDataFrameToGroup(const DataFramePtr& dataFrame, const Id& groupId) const;

    // removes the dataframe from the Files node and from every group node
    void removeDataFrame(const Id& dataFrameId) const;

    void removeDataFrameFromGroup(const Id& dataFrameId, const Id& groupId) const;

    void removeGroup(const Id& groupId) const;

    void setWorkspaceName(const std::string& name) const;

    void setGroupName(const Id& groupId, const std::string& name) const;

    void selectTreeItem(const std::string& label) const;

    // context menu for the item under pos (viewport coordinates), null if there is none
    std::unique_ptr<QMenu> buildContextMenu(const QPoint& pos);

    WorkspaceTree(const WorkspaceTree&) = delete;

    WorkspaceTree(WorkspaceTree&&) = delete;

    WorkspaceTree& operator=(const WorkspaceTree&) = delete;

    WorkspaceTree& operator=(WorkspaceTree&&) = delete;

   signals:
    void loadDataFrameRequested();

    void deleteDataFrameRequested(const Id& dataFrameId);

    void generateReportRequested(const Id& dataFrameId);

    void createGroupRequested();

    void deleteGroupRequested(const Id& groupId);

    void dataFrameDroppedOnGroup(const Id& dataFrameId, const Id& groupId);

    void removeDataFrameFromGroupRequested(const Id& dataFrameId, const Id& groupId);

    void workspaceRenameCommitted(const std::string& newName);

    void groupRenameCommitted(const Id& groupId, const std::string& newName);

    // TODO no receiver yet - transforms are not implemented
    void createTransformRequested();

   public slots:
    void showContextMenu(const QPoint& pos);

    void renameWorkspace();

    void renameGroup(QTreeWidgetItem* item);

   protected:
    void dropEvent(QDropEvent* event) override;

    void startDrag(Qt::DropActions supportedActions) override;

    void closeEditor(QWidget* editor, QAbstractItemDelegate::EndEditHint hint) override;

   private:
    void initTree();

    void startEditing(WorkspaceTreeItemRawPtr item);

    void stopEditing();

    void itemEdited(QTreeWidgetItem* item, int column);

    WorkspaceTreeItemRawPtr findNode(const QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId) const;

    static void deleteNodes(QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId);
};

}  // namespace dtp

#endif
