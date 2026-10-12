#include "WorkspaceTree.h"

#include <qdrag.h>
#include <spdlog/sinks/basic_file_sink.h>

#include "WorkspaceNode.h"
#include "WorkspaceTreeItem.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "model/Report.h"
#include "model/ReportCreatedMessage.h"
#include "model/WorkspaceMessage.h"

namespace dtp {

static auto logger = spdlog::basic_logger_mt("WorkspaceTree", LOG_FILE());

// qDeleteAll() only deletes the items in the list handed to it -- it does not walk
// into their own children, so a flat qDeleteAll(item->takeChildren()) leaks any
// grandchildren. Detach and delete the whole subtree recursively instead.
static void deleteItemTree(QTreeWidgetItem* item) {
    if (item == nullptr) return;
    const QList<QTreeWidgetItem*> children = item->takeChildren();
    for (QTreeWidgetItem* child : children) {
        deleteItemTree(child);
    }
    delete item;
}

WorkspaceTree::WorkspaceTree(QWidget* parent) : QTreeWidget(parent) {
    setDragDropMode(InternalMove);
    initTree();

    connect(this, &QTreeWidget::itemChanged, this, &WorkspaceTree::itemEdited);
    connect(this, &QWidget::customContextMenuRequested, this, &WorkspaceTree::showContextMenu);

    PubSub::instance()->subscribe(WorkspaceDeletedMessage::typeID, this);
    PubSub::instance()->subscribe(ReportCreatedMessage::typeID, this);
}

WorkspaceTree::~WorkspaceTree() {
    PubSub::instance()->unsubscribeAll(this);
    delete _transforms;
}

void WorkspaceTree::initTree() {
    _root = new WorkspaceTreeItem();
    _root->disableDrag();

    _dataFrames = new WorkspaceTreeItem();
    _dataFrames->disableDrag();

    _groups = new WorkspaceTreeItem();
    _groups->disableDrag();

    _reports = new WorkspaceTreeItem();
    _reports->disableDrag();

    _transforms = new WorkspaceTreeItem();
    _transforms->disableDrag();

    setIndentation(10);
    clear();
    addTopLevelItem(_root);

    QFont mainFont = QFont();
    mainFont.setBold(true);

    // workspace item
    _root->setText(0, "My Workspace");
    _root->setFont(0, mainFont);
    _root->setToolTip(0, "Workspace is a collection of related files and data frames");
    QIcon iconWorkspace = QIcon(":/image/files-and-folders.png");
    _root->setIcon(0, iconWorkspace);

    // files items
    _dataFrames->setText(0, "Files");
    _dataFrames->setToolTip(0, "All loaded files");
    _dataFrames->setFont(0, mainFont);

    QIcon iconFiles = QIcon(":/image/dataframes.png");
    _dataFrames->setIcon(0, iconFiles);

    _dataFrames->setWorkspaceData(NODE_DATAFRAME_ALL, NO_ID);
    _root->addChild(_dataFrames);

    // groups item
    _groups->setText(0, "Groups");
    _groups->setToolTip(0, "Group files into logical categories");
    _groups->setFont(0, mainFont);
    QIcon iconGroups = QIcon(":/image/group.png");
    _groups->setIcon(0, iconGroups);

    _groups->setWorkspaceData(NODE_GROUP_ALL, NO_ID);
    _root->addChild(_groups);

    // reports item
    _reports->setText(0, "Reports");
    _reports->setToolTip(0, "Reports on Data Files");
    _reports->setFont(0, mainFont);
    QIcon iconReports = QIcon(":/image/paper.png");
    _reports->setIcon(0, iconReports);

    _reports->setWorkspaceData(NODE_REPORT_ALL, NO_ID);
    _root->addChild(_reports);

    // transforms
    // transformsItem->setText(0, "Transforms");
    // transformsItem->setWorkspaceData(NODE_TRANSFORM_ALL, NO_ID);
    // root->addChild(transformsItem.get());

    _root->setExpanded(true);
    _dataFrames->setExpanded(true);
}

void WorkspaceTree::handleMessage(Message* msg) {
    if (msg == nullptr) {
        logger->error("PubSubMessage was null");
        return;
    }
    switch (msg->id()) {
        case WorkspaceDeletedMessage::typeID: {
            removeWorkspace();
            break;
        }
        case ReportCreatedMessage::typeID: {
            const ReportCreatedMessage* dm = dynamic_cast<ReportCreatedMessage*>(msg);
            if (dm == nullptr) return;
            addReport(dm->dataFrame(), dm->report());
            break;
        }
    }
}

void WorkspaceTree::removeWorkspace() const {
    for (QTreeWidgetItem* child : _dataFrames->takeChildren()) {
        deleteItemTree(child);
    }

    for (QTreeWidgetItem* group : _groups->takeChildren()) {
        deleteItemTree(group);
    }

    for (QTreeWidgetItem* report : _reports->takeChildren()) {
        deleteItemTree(report);
    }
}

void WorkspaceTree::setWorkspace(const WorkspacePtr& w) {
    _root->setWorkspaceData(NODE_WORKSPACE, w->id());
    _root->setText(0, QString(w->name().c_str()));

    // add file groups to tree
    FileGroupVector workspaceGroups = w->allGroups();
    for (const FileGroupPtr& grp : workspaceGroups) {
        addGroup(grp, false);
    }
    _groups->sortChildren(0, Qt::AscendingOrder);
    if (!workspaceGroups.empty()) _groups->setExpanded(true);

    // add saved reports - their dataframes are already registered (Workspace::load waits for them)
    for (const TextDocumentPtr& report : w->allReports()) {
        const Id dataFrameId = getReportDataFrameId(report);
        const DataFramePtr df = w->getDataFrame(dataFrameId);
        if (df == nullptr) {
            logger->warn("Report {} not added to tree: dataframe [{}] not in workspace {}", getReportId(report).toStdString(), dataFrameId,
                         w->name());
            continue;
        }
        addReportItem(df, report);
    }
    _reports->sortChildren(0, Qt::AscendingOrder);
    if (_reports->childCount() > 0) _reports->setExpanded(true);
}

// Leaf node (dataframe/report) common setup: no children, no drops, name and document icon.
// The caller sets the workspace data and attaches it to its parent.
static WorkspaceTreeItem* makeLeafItem(const std::string& name) {
    WorkspaceTreeItem* item = new WorkspaceTreeItem();  // QT should destroy
    item->setFlags((item->flags() & ~Qt::ItemIsDropEnabled) | Qt::ItemNeverHasChildren);
    item->setText(0, name.c_str());
    item->setIcon(0, QIcon(":/image/document.png"));
    return item;
}

void WorkspaceTree::addDataFrame(const DataFramePtr& dataFrame) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(dataFrame->name());
    frameItem->setWorkspaceData(NODE_DATAFRAME, dataFrame->id());
    _dataFrames->addChild(frameItem);
    _dataFrames->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
}

WorkspaceTreeItemRawPtr WorkspaceTree::addReportItem(const DataFramePtr& dataFrame, const TextDocumentPtr& report) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(dataFrame->name());
    frameItem->setWorkspaceReport(NODE_REPORT, dataFrame->id(), report);
    _reports->addChild(frameItem);
    return frameItem;
}

void WorkspaceTree::addReport(const DataFramePtr& dataFrame, const TextDocumentPtr& report) const {
    const WorkspaceTreeItemRawPtr frameItem = addReportItem(dataFrame, report);
    _reports->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
    _reports->setExpanded(true);
    selectionModel()->clearSelection();
    frameItem->setSelected(true);
}

void WorkspaceTree::addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode) {
    WorkspaceTreeItem* frameItem = makeLeafItem(dataFrame->name());
    frameItem->setWorkspaceData(NODE_GROUP_DATAFRAME, dataFrame->id());
    groupNode->addChild(frameItem);
    groupNode->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
}

void WorkspaceTree::addDataFrameToGroup(const DataFramePtr& dataFrame, const Id& groupId) const {
    const WorkspaceTreeItemRawPtr groupNode = findNode(_groups, NODE_GROUP, groupId);
    if (groupNode == nullptr) {
        logger->warn("addDataFrameToGroup: group {} not found in tree", groupId);
        return;
    }
    addDataFrameToGroup(dataFrame, groupNode);
    groupNode->setExpanded(true);
}

void WorkspaceTree::addGroup(const FileGroupPtr& newGroup, bool edit) {
    WorkspaceTreeItem* singleGroupItem = new WorkspaceTreeItem();
    QIcon groupIcon = QIcon(":/image/folder.png");
    singleGroupItem->setIcon(0, groupIcon);
    singleGroupItem->setText(0, newGroup->name().c_str());
    singleGroupItem->setWorkspaceData(NODE_GROUP, newGroup->id());  // save group id
    _groups->addChild(singleGroupItem);
    _groups->setExpanded(true);
    if (edit) startEditing(singleGroupItem);

    // add group files
    for (const DataFramePtr& df : newGroup->dataFrames()) {
        addDataFrameToGroup(df, singleGroupItem);
    }
}

void WorkspaceTree::removeDataFrame(const Id& dataFrameId) const {
    deleteNodes(_dataFrames, NODE_DATAFRAME, dataFrameId);
    for (int i = 0; i < _groups->childCount(); ++i) {
        deleteNodes(_groups->child(i), NODE_GROUP_DATAFRAME, dataFrameId);
    }
}

void WorkspaceTree::removeDataFrameFromGroup(const Id& dataFrameId, const Id& groupId) const {
    QTreeWidgetItem* groupNode = findNode(_groups, NODE_GROUP, groupId);
    if (groupNode == nullptr) {
        logger->warn("removeDataFrameFromGroup: group {} not found in tree", groupId);
        return;
    }
    deleteNodes(groupNode, NODE_GROUP_DATAFRAME, dataFrameId);
}

void WorkspaceTree::removeGroup(const Id& groupId) const {
    deleteNodes(_groups, NODE_GROUP, groupId);
}

void WorkspaceTree::setWorkspaceName(const std::string& name) const {
    _root->setText(0, QString(name.c_str()));
}

void WorkspaceTree::setGroupName(const Id& groupId, const std::string& name) const {
    QTreeWidgetItem* groupNode = findNode(_groups, NODE_GROUP, groupId);
    if (groupNode == nullptr) return;
    groupNode->setText(0, QString(name.c_str()));
    _groups->sortChildren(0, Qt::AscendingOrder);
}

WorkspaceTreeItemRawPtr WorkspaceTree::findNode(const QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId) {
    for (int i = 0; i < parent->childCount(); ++i) {
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(parent->child(i));
        if (node == nullptr) continue;
        const WorkspaceTreeData data = node->workSpaceData();
        if (data.nodeId == nodeId && data.itemObjectId == objectId) return node;
    }
    return nullptr;
}

// deletes every direct child of parent matching the node type and object id
void WorkspaceTree::deleteNodes(QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId) {
    for (int i = parent->childCount() - 1; i >= 0; --i) {
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(parent->child(i));
        if (node == nullptr) continue;
        const WorkspaceTreeData data = node->workSpaceData();
        if (data.nodeId != nodeId || data.itemObjectId != objectId) continue;
        parent->removeChild(node);
        deleteItemTree(node);
    }
}

void WorkspaceTree::selectTreeItem(const std::string& label) const {
    QList<QTreeWidgetItem*> clist = findItems(QString(label.c_str()), Qt::MatchExactly | Qt::MatchRecursive, 0);
    selectionModel()->clearSelection();
    // should be one only
    for (QTreeWidgetItem* item : clist) {
        item->setSelected(true);
    }
}

// pfrevent drag of folders
void WorkspaceTree::startDrag(Qt::DropActions supportedActions) {
    QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;
    const WorkspaceTreeItem* draggedItem = dynamic_cast<WorkspaceTreeItem*>(sel.first());
    if (draggedItem != nullptr && draggedItem->workSpaceData().nodeId != NODE_DATAFRAME) {
        QDrag::cancel();  // only allow dragging of data frames
        return;
    }
    QTreeWidget::startDrag(supportedActions);
}

// Dataframes can only be dropped on groups. The tree never moves items itself: the controller
// decides whether the drop is valid (e.g. not a duplicate) and adds the group node if it is.
void WorkspaceTree::dropEvent(QDropEvent* event) {
    const WorkspaceTreeItemRawPtr targetItem = dynamic_cast<WorkspaceTreeItemRawPtr>(itemAt(event->position().toPoint()));
    const WorkspaceTreeItemRawPtr draggedItem = dynamic_cast<WorkspaceTreeItemRawPtr>(currentItem());

    // CopyAction so QAbstractItemView::startDrag never removes the dragged Files node
    event->setDropAction(Qt::CopyAction);
    event->accept();

    if (targetItem == nullptr || draggedItem == nullptr) return;
    const WorkspaceTreeData targetData = targetItem->workSpaceData();
    const WorkspaceTreeData draggedData = draggedItem->workSpaceData();
    if (targetData.nodeId != NODE_GROUP || draggedData.nodeId != NODE_DATAFRAME) return;

    emit dataFrameDroppedOnGroup(draggedData.itemObjectId, targetData.itemObjectId);
}

void WorkspaceTree::renameWorkspace() {
    startEditing(_root);
}

void WorkspaceTree::renameGroup(QTreeWidgetItem* item) {
    // only group nodes are renameable this way
    const WorkspaceTreeItemRawPtr groupItem = dynamic_cast<WorkspaceTreeItemRawPtr>(item);
    if (groupItem == nullptr || groupItem->workSpaceData().nodeId != NODE_GROUP) return;
    startEditing(groupItem);
}

// setFlags() emits itemChanged, so the editable flag is set before _editing and cleared after,
// keeping itemEdited() from treating the flag change as a committed edit
void WorkspaceTree::startEditing(WorkspaceTreeItemRawPtr item) {
    // one inline edit at a time - QAbstractItemView refuses to open a second editor anyway
    if (state() == EditingState) return;
    stopEditing();
    item->setFlags(item->flags() | Qt::ItemIsEditable);
    _editing = item;
    editItem(item, 0);
}

void WorkspaceTree::stopEditing() {
    if (_editing == nullptr) return;
    const WorkspaceTreeItemRawPtr item = _editing;
    _editing = nullptr;
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
}

// edit committed - commitData (itemChanged) always arrives before closeEditor
void WorkspaceTree::itemEdited(QTreeWidgetItem* item, int column) {
    if (_editing == nullptr || item != _editing || column != 0) return;

    const WorkspaceTreeData data = _editing->workSpaceData();
    const std::string newName = item->text(0).toStdString();
    stopEditing();

    switch (data.nodeId) {
        case NODE_WORKSPACE:
            emit workspaceRenameCommitted(newName);
            break;
        case NODE_GROUP:
            emit groupRenameCommitted(data.itemObjectId, newName);
            _groups->sortChildren(0, Qt::AscendingOrder);
            break;
        default:
            break;
    }
}

WorkspaceTreeItemRawPtr WorkspaceTree::rootItem() const {
    return _root;
}

WorkspaceTreeItemRawPtr WorkspaceTree::dataFramesItem() const {
    return _dataFrames;
}

WorkspaceTreeItemRawPtr WorkspaceTree::groupsItem() const {
    return _groups;
}

WorkspaceTreeItemRawPtr WorkspaceTree::reportsItem() const {
    return _reports;
}

WorkspaceTreeItemRawPtr WorkspaceTree::transformsItem() const {
    return _transforms;
}

// edit cancelled (or committed unchanged) - make sure the item does not stay editable
void WorkspaceTree::closeEditor(QWidget* editor, QAbstractItemDelegate::EndEditHint hint) {
    QTreeWidget::closeEditor(editor, hint);
    stopEditing();
}

void WorkspaceTree::showContextMenu(const QPoint& pos) {
    const std::unique_ptr<QMenu> menu = buildContextMenu(pos);
    if (menu == nullptr) return;
    // customContextMenuRequested positions are in viewport coordinates for item views
    menu->exec(viewport()->mapToGlobal(pos));
}

// The menu is parented to the tree for styling, so it must not outlive the tree.
std::unique_ptr<QMenu> WorkspaceTree::buildContextMenu(const QPoint& pos) {
    const WorkspaceTreeItemRawPtr item = dynamic_cast<WorkspaceTreeItemRawPtr>(itemAt(pos));
    if (item == nullptr) return nullptr;

    const WorkspaceTreeData data = item->workSpaceData();
    const Id id = data.itemObjectId;
    std::unique_ptr<QMenu> menu = std::make_unique<QMenu>(this);

    switch (data.nodeId) {
        case NODE_WORKSPACE: {
            connect(menu->addAction("Rename Workspace"), &QAction::triggered, this, &WorkspaceTree::renameWorkspace);
            break;
        }
        case NODE_DATAFRAME_ALL: {
            connect(menu->addAction("Load Data Frame"), &QAction::triggered, this, &WorkspaceTree::loadDataFrameRequested);
            break;
        }
        case NODE_GROUP_ALL: {
            connect(menu->addAction("Create Group"), &QAction::triggered, this, &WorkspaceTree::createGroupRequested);
            break;
        }
        case NODE_GROUP: {
            connect(menu->addAction("Rename Group"), &QAction::triggered, this, [this, item] { renameGroup(item); });
            menu->addSeparator();
            connect(menu->addAction("Delete Group"), &QAction::triggered, this, [this, id] { emit deleteGroupRequested(id); });
            break;
        }
        case NODE_TRANSFORM_ALL: {
            connect(menu->addAction("Create Transform"), &QAction::triggered, this, &WorkspaceTree::createTransformRequested);
            break;
        }
        case NODE_DATAFRAME: {
            connect(menu->addAction("Generate Report"), &QAction::triggered, this, [this, id] { emit generateReportRequested(id); });
            menu->addSeparator();
            connect(menu->addAction("Delete"), &QAction::triggered, this, [this, id] { emit deleteDataFrameRequested(id); });
            break;
        }
        case NODE_GROUP_DATAFRAME: {
            const WorkspaceTreeItemRawPtr groupItem = dynamic_cast<WorkspaceTreeItemRawPtr>(item->parent());
            if (groupItem == nullptr) return nullptr;
            const Id groupId = groupItem->workSpaceData().itemObjectId;
            connect(menu->addAction("Remove From Group"), &QAction::triggered, this,
                    [this, id, groupId] { emit removeDataFrameFromGroupRequested(id, groupId); });
            break;
        }
        default:
            return nullptr;
    }
    return menu;
}

}  // namespace dtp
