#ifndef DTP_CUSTOMTREEWIDGET_H
#define DTP_CUSTOMTREEWIDGET_H
#include <QDropEvent>
#include <QMenu>
#include <QTreeWidget>

#include <memory>
#include <string>

#include "WorkspaceTreeItem.h"
#include "core/ISubscriber.h"
#include "dtp/model/ScriptLanguage.h"
#include "model/FileGroup.h"
#include "model/ReportCreatedMessage.h"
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
    WorkspaceTreeItemRawPtr _scripts = nullptr;
    WorkspaceTreeItemRawPtr _transforms = nullptr;
    // item currently open in the inline editor (workspace or group), null when not editing
    WorkspaceTreeItemRawPtr _editing = nullptr;
    // true when the current theme background is dark - nodes then use the *_dark icons
    bool _darkIcons = false;

   public:
    explicit WorkspaceTree(QWidget* parent = nullptr);

    ~WorkspaceTree() override;

    void handleMessage(Message& msg) override;

    // populates the workspace name, its groups and its saved reports - the workspace is not retained
    void setWorkspace(const WorkspacePtr& w);

    void removeWorkspace();

    WorkspaceTreeItemRawPtr rootItem() const;

    WorkspaceTreeItemRawPtr dataFramesItem() const;

    WorkspaceTreeItemRawPtr groupsItem() const;

    WorkspaceTreeItemRawPtr reportsItem() const;

    WorkspaceTreeItemRawPtr scriptsItem() const;

    WorkspaceTreeItemRawPtr transformsItem() const;

    // item open in the inline editor (workspace or group), null when not editing
    WorkspaceTreeItemRawPtr editingItem() const;

    void addGroup(const FileGroupPtr& newGroup, bool edit);

    void addDataFrame(const DataFramePtr& newDataFrame) const;

    void addReport(const DataFramePtr& dataFrame, const TextDocumentPtr& report);

    WorkspaceTreeItemRawPtr addScriptItem(const DataFramePtr& dataFrame, const TextDocumentPtr& script) const;

    void addScript(const DataFramePtr& dataFrame, const TextDocumentPtr& script) const;

    // removes the Reports node holding this document
    void removeReport(const TextDocumentPtr& report) const;

    // removes the Scripts node holding this document
    void removeScript(const TextDocumentPtr& script) const;

    // relabels the Reports/Scripts node holding this document
    void setDocumentName(const TextDocumentPtr& document, const std::string& name) const;

    static void addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode);

    void addDataFrameToGroup(const DataFramePtr& dataFrame, const Id& groupId) const;

    // removes the dataframe from the Files node and from every group node
    void removeDataFrame(const Id& dataFrameId) const;

    void removeDataFrameFromGroup(const Id& dataFrameId, const Id& groupId) const;

    void removeGroup(const Id& groupId);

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

    void generateScriptRequested(const Id& dataFrameId, api::ScriptLanguage language);

    // report or script document; currentName is its tree label
    void renameDocumentRequested(const TextDocumentPtr& document, const std::string& currentName);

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

    // sets the icon of every node to match _darkIcons
    void updateIcons() const;

    // adds a report leaf without sorting or selecting it
    WorkspaceTreeItemRawPtr addReportItem(const DataFramePtr& dataFrame, const TextDocumentPtr& report) const;

    void startEditing(WorkspaceTreeItemRawPtr item);

    void stopEditing();

    void itemEdited(QTreeWidgetItem* item, int column);

    static WorkspaceTreeItemRawPtr findNode(const QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId);

    static void deleteNodes(const QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId);
};

}  // namespace dtp

#endif
