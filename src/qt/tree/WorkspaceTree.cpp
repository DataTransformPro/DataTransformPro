#include "WorkspaceTree.h"

#include <qdrag.h>
#include <QMenu>
#include <QApplication>
#include <spdlog/sinks/basic_file_sink.h>

#include "TreeHelper.h"
#include "WorkspaceNode.h"
#include "WorkspaceTreeItem.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "model/FileGroup.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrameMessage.h"
#include "worker/ReportGenerator.h"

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

    PubSub::instance()->subscribe(WorkspaceDeletedMessage::typeID, this);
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
    }
}

void WorkspaceTree::removeWorkspace() const {
    for (QTreeWidgetItem* child : _dataFrames->takeChildren()) {
        deleteItemTree(child);
    }

    for (QTreeWidgetItem* group : groupsItem()->takeChildren()) {
        deleteItemTree(group);
    }
}

void WorkspaceTree::setWorkspace(const std::shared_ptr<Workspace>& w) {
    _workspace = w;
    _root->setWorkspaceData(NODE_WORKSPACE, _workspace->id());
    _root->setText(0, QString(_workspace->name().c_str()));

    // add file groups to tree
    FileGroupVector workspaceGroups = _workspace->allGroups();
    for (const FileGroupPtr& grp : workspaceGroups) {
        addGroup(grp, false);
    }
    _groups->sortChildren(0, Qt::AscendingOrder);
    if (!workspaceGroups.empty()) _groups->setExpanded(true);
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

void WorkspaceTree::addReport(const SingleReportPtr& report) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(report->name());
    frameItem->setWorkspaceReport(NODE_REPORT, report);
    _reports->addChild(frameItem);
    _reports->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
}

void WorkspaceTree::addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode) {
    WorkspaceTreeItem* frameItem = makeLeafItem(dataFrame->name());
    frameItem->setWorkspaceData(NODE_GROUP_DATAFRAME, dataFrame->id());
    groupNode->addChild(frameItem);
    groupNode->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
}

void WorkspaceTree::addGroup(const FileGroupPtr& newGroup, bool edit) {
    WorkspaceTreeItem* singleGroupItem = new WorkspaceTreeItem();
    QIcon groupIcon = QIcon(":/image/folder.png");
    singleGroupItem->setIcon(0, groupIcon);
    singleGroupItem->setText(0, newGroup->name().c_str());
    singleGroupItem->setWorkspaceData(NODE_GROUP, newGroup->id());  // save group id
    _groups->addChild(singleGroupItem);
    _groups->setExpanded(true);
    if (edit) {
        // Connect to itemChanged signal to handle rename after editing
        connect(this, &QTreeWidget::itemChanged, this, &WorkspaceTree::groupRenamed, Qt::UniqueConnection);

        // edit it straight away
        singleGroupItem->setFlags(singleGroupItem->flags() | Qt::ItemIsEditable);
        editItem(singleGroupItem, 0);
    }

    // add group files
    for (const DataFramePtr& df : newGroup->dataFrames()) {
        addDataFrameToGroup(df, singleGroupItem);
    }
}

void WorkspaceTree::groupRenamed(QTreeWidgetItem* item, int column) const {
    if (column == 0) {
        const WorkspaceTreeItem* workspaceItem = dynamic_cast<WorkspaceTreeItem*>(item);
        if (workspaceItem == nullptr) {
            logger->warn("groupRenamed: renamed item is not a WorkspaceTreeItem");
            return;
        }
        WorkspaceTreeData meta = workspaceItem->workSpaceData();
        const FileGroupPtr grp = _workspace->getFileGroup(meta.itemObjectId);
        if (grp) {
            const std::string newName = item->text(0).toStdString();
            if (!newName.empty() && newName != grp->name()) {
                grp->rename(newName);
                disconnect(this, &QTreeWidget::itemChanged, this, &WorkspaceTree::groupRenamed);
            }
        } else
            logger->warn("Group {} not found in workspace. This should not happen when updating", meta.itemObjectId);
        _groups->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
    }
}

// assumes each node is uniquely named.....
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
    const WorkspaceTreeItemRawPtr draggedItem = dynamic_cast<WorkspaceTreeItemRawPtr>(sel.first());
    if (draggedItem != nullptr && draggedItem->workSpaceData().nodeId != NODE_DATAFRAME) {
        QDrag::cancel();  // only allow dragging of data frames
        return;
    }
    QTreeWidget::startDrag(supportedActions);
}

// handle all the permutations of nodes dropped on nodes
// this public to aid in testing
void WorkspaceTree::dropEvent(QDropEvent* event) {
    QTreeWidgetItem* target = itemAt(event->position().toPoint());
    if (target == nullptr) {
        // dragged outside tree on not on a tree node
        QDrag::cancel();
        event->accept();
        return;
    }

    const WorkspaceTreeItemRawPtr targetItem = dynamic_cast<WorkspaceTreeItemRawPtr>(target);
    const WorkspaceTreeItemRawPtr draggedItem = dynamic_cast<WorkspaceTreeItemRawPtr>(currentItem());

    if (targetItem != nullptr && draggedItem != nullptr) {
        // Dataframes can only be dropped on groups
        WorkspaceTreeData targetData = targetItem->workSpaceData();

        if (targetData.nodeId == NODE_GROUP) {
            const FileGroupPtr group = _workspace->getFileGroup(targetData.itemObjectId);
            if (group) {
                WorkspaceTreeData draggedData = draggedItem->workSpaceData();
                const DataFramePtr df = _workspace->getDataFrame(draggedData.itemObjectId);
                if (df) {
                    if (!group->addDataFrame(df))
                        QDrag::cancel();  // cancel dropping duplicates
                    else {
                        // we need to create the WorkspaceTreeItem ourselves - the inherited drop behaviour creates a
                        // plain QTreeWidgetItem, which has no WorkspaceTreeData, breaking later drags of this item
                        addDataFrameToGroup(df, targetItem);
                        logger->info("Added dataframe {} to group {}", df->name(), group->name());
                        targetItem->setExpanded(true);
                    }
                } else {
                    logger->warn("WorkspaceTreeData.itemObjectId specified a dataframe id [{}] which was not found in workspace [{}-{}]",
                                 draggedData.itemObjectId, _workspace->id(), _workspace->name());
                }
            }
        }
    } else {
        QDrag::cancel();  // only allow dragging onto groups
    }
    event->accept();
}

void WorkspaceTree::renameWorkspace() {
    // Connect to itemChanged signal to handle rename after editing
    // connect(tree, &QTreeWidget::itemChanged, this, &WorkspaceTree::groupRenamed);
    _root->setFlags(_root->flags() | Qt::ItemIsEditable);
    _edited = true;
    editItem(_root, 0);
}

void WorkspaceTree::treeEditComplete(QTreeWidgetItem* item, int d) {
    if ((item->flags() & Qt::ItemIsEditable) && _edited) {
        item->setFlags(item->flags() ^ Qt::ItemIsEditable);
        _edited = false;
        std::string oldName = _workspace->name();
        std::string newName = item->text(0).toStdString();
        if (newName == "") {
            item->setText(0, QString(oldName.c_str()));  // undo
        } else if (oldName != newName) {
            _workspace->rename(newName);
            std::shared_ptr<PubSub> ps = PubSub::instance();

            RenamedWorkspaceMessage msg(_workspace, oldName, newName);
            ps->publish(msg);
        } else {
            logger->debug("Workspace not renamed, as new name same as old name: {} -> {}", oldName, newName);
        }
    }
}

// create all context menus
// if in testing mode return a non-null Menu pointer to check menu contents
void WorkspaceTree::contextMenu(const QPoint& pos, QMainWindow* parent, bool testMode) const {
    const QTreeWidgetItem* item = itemAt(pos);
    if (item == nullptr) return;

    const unsigned nodeType = item->data(0, Qt::UserRole).toUInt();

    const QPoint menuPos(pos.x(), pos.y() + 10);
    QMenu menu(parent);

    switch (nodeType) {
        case NODE_WORKSPACE: {
            QAction* renameAction = new QAction("Rename Workspace", &menu);
            parent->connect(renameAction, &QAction::triggered, this, &WorkspaceTree::renameWorkspace);
            if (testMode) {
                renameAction->trigger();
                menu.close();
            } else {
                menu.addAction(renameAction);
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
        case NODE_DATAFRAME_ALL: {
            QAction* loadDataFrameAction = new QAction("Load Data Frame", &menu);
            parent->connect(loadDataFrameAction, &QAction::triggered, this, &WorkspaceTree::loadDataFrameAction);
            if (testMode) {
                loadDataFrameAction->trigger();
                menu.close();
            } else {
                menu.addAction(loadDataFrameAction);
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
        case NODE_GROUP_ALL: {
            QAction* createGroup = new QAction("Create Group", &menu);
            parent->connect(createGroup, &QAction::triggered, this, &WorkspaceTree::createGroupAction);
            if (testMode) {
                createGroup->trigger();
                menu.close();
            } else {
                menu.addAction(createGroup);
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
        case NODE_GROUP: {
            QAction* renameGroup = new QAction("Rename Group", &menu);
            parent->connect(renameGroup, &QAction::triggered, this, &WorkspaceTree::renameGroupAction);
            menu.addAction(renameGroup);
            //----------------
            QAction* deleteGroup = new QAction("Delete Group", &menu);
            parent->connect(deleteGroup, &QAction::triggered, this, &WorkspaceTree::deleteGroupAction);
            menu.addAction(deleteGroup);
            if (testMode) {
                renameGroup->trigger();  // menu is not shown so actionAt() would be null - trigger rename explicitly
                menu.close();
            } else {
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
        case NODE_TRANSFORM_ALL: {
            QAction* createTransformAction = new QAction("Create Transform", &menu);
            parent->connect(createTransformAction, &QAction::triggered, this, &WorkspaceTree::createTransformAction);
            if (testMode) {
                createTransformAction->trigger();
                menu.close();
            } else {
                menu.addAction(createTransformAction);
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
        case NODE_DATAFRAME: {
            processDataFrameContextMenu(parent, menu, menuPos, testMode);
            break;
        }
        case NODE_GROUP_DATAFRAME: {
            QAction* deleteDataFrameFromGroupAction = new QAction("Remove From Group", &menu);
            parent->connect(deleteDataFrameFromGroupAction, &QAction::triggered, this, &WorkspaceTree::deleteDataFrameFromGroupAction);
            if (testMode) {
                deleteDataFrameFromGroupAction->trigger();
                menu.close();
            } else {
                menu.addAction(deleteDataFrameFromGroupAction);
                menu.exec(parent->mapToGlobal(menuPos));
            }
            break;
        }
    }
}

// right click on a dataframe
void WorkspaceTree::processDataFrameContextMenu(QMainWindow* parent, QMenu& menu, const QPoint& menuPos, bool testMode) const {
    // GENERATE REPORT
    QAction* generateReportAction = new QAction("Generate Report", &menu);
    parent->connect(generateReportAction, &QAction::triggered, this, &WorkspaceTree::generateReportAction);
    if (testMode) {
        generateReportAction->trigger();
        menu.close();
    } else {
        menu.addAction(generateReportAction);
    }

    // DELETE
    QAction* deleteDataFrameAction = new QAction("Delete", &menu);
    parent->connect(deleteDataFrameAction, &QAction::triggered, this, &WorkspaceTree::deleteDataFrameAction);
    if (testMode) {
        deleteDataFrameAction->trigger();
        menu.close();
    } else {
        menu.addAction(deleteDataFrameAction);
        menu.exec(parent->mapToGlobal(menuPos));
    }
}

void WorkspaceTree::deleteDataFrameAction() const {
    const QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;

    try {
        WorkspaceTreeItem* item = dynamic_cast<WorkspaceTreeItem*>(sel.at(0));
        if (item == nullptr) {
            logger->warn("deleteDataFrameAction: selected item is not a WorkspaceTreeItem");
            return;
        }
        WorkspaceTreeData data = item->workSpaceData();

        // remove from group nodes
        deleteDataFrameFromAllGroups(data.itemObjectId);

        // remove DF node
        _dataFrames->removeChild(item);
        deleteItemTree(item);

        // prepare others for DF deletion
        std::shared_ptr<PubSub> ps = PubSub::instance();
        DataFramePrepareDeleteMessage msg(data.itemObjectId);
        ps->publish(msg);

        // update model
        _workspace->removeDataFrame(data.itemObjectId);  // dataframe is GONE
    } catch (std::exception& e) {
        logger->critical("WorkspaceTree::deleteDataFrameAction: unhandled exception {}", e.what());
    }
}

void WorkspaceTree::generateReportAction() const {
    const QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;

    try {
        const WorkspaceTreeItem* item = dynamic_cast<WorkspaceTreeItem*>(sel.at(0));
        if (item == nullptr) {
            logger->warn("generateReportAction: selected item is not a WorkspaceTreeItem");
            return;
        }
        const WorkspaceTreeData data = item->workSpaceData();
        Id dataframe = data.itemObjectId;

        const DataFramePtr df = _workspace->getDataFrame(dataframe);

        if (df) {
            // TODO synchronous busy cursor
            ReportGenerator gen(df);

            SingleReportPtr report;
            {
                // restore the cursor even if run() throws
                struct WaitCursorGuard {
                    WaitCursorGuard() {
                        QApplication::setOverrideCursor(Qt::WaitCursor);
                    }

                    ~WaitCursorGuard() {
                        QApplication::restoreOverrideCursor();
                    }
                } cursorGuard;

                report = gen.run();
            }

            addReport(report);
        } else {
            logger->error("Could not generate report. Dataframe [{}] not found in workspace [{}]", dataframe, _workspace->name());
        }
    } catch (std::exception& e) {
        logger->critical("WorkspaceTree::generateReportAction: unhandled exception {}", e.what());
    }
}

void WorkspaceTree::deleteDataFrameFromGroupAction() const {
    const QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;
    try {
        WorkspaceTreeItem* dfItem = dynamic_cast<WorkspaceTreeItem*>(sel.at(0));
        if (dfItem != nullptr) {
            WorkspaceTreeData data = dfItem->workSpaceData();
            WorkspaceTreeItem* groupItem = dynamic_cast<WorkspaceTreeItem*>(dfItem->parent());
            if (groupItem != nullptr) {
                WorkspaceTreeData groupData = groupItem->workSpaceData();
                // update model
                FileGroupPtr fg = _workspace->getFileGroup(groupData.itemObjectId);
                if (fg == nullptr) {
                    logger->warn("deleteDataFrameFromGroupAction: group {} not found in workspace", groupData.itemObjectId);
                    return;
                }
                fg->removeFrame(data.itemObjectId);
                groupItem->removeChild(dfItem);
                deleteItemTree(dfItem);
            }
        }
        // TODO maybe fire an event for DF deleted from group
    } catch (std::exception& e) {
        logger->critical("WorkspaceTree::deleteDataFrameFromGroupAction: unhandled exception {}", e.what());
    }
}

void WorkspaceTree::deleteDataFrameFromAllGroups(const Id& dataframe) const {
    // UI  updates only
    //  delete DF from any group nodes
    for (int i = 0; i < _groups->childCount(); ++i) {
        WorkspaceTreeItem* groupNode = dynamic_cast<WorkspaceTreeItem*>(_groups->child(i));
        if (groupNode && groupNode->workSpaceData().nodeId == NODE_GROUP) {
            // Search through all children of this group node
            for (int j = groupNode->childCount() - 1; j >= 0; --j) {
                WorkspaceTreeItem* childNode = dynamic_cast<WorkspaceTreeItem*>(groupNode->child(j));
                if (childNode && childNode->workSpaceData().nodeId == NODE_GROUP_DATAFRAME) {
                    // Check if this DataFrame child matches the ID we want to delete
                    if (childNode->workSpaceData().itemObjectId == dataframe) {
                        groupNode->removeChild(childNode);
                        deleteItemTree(childNode);
                        break;  // Found and deleted, move to next group
                    }
                }
            }
        }
    }
}

void WorkspaceTree::loadDataFrameAction() {
    std::shared_ptr<PubSub> ps = PubSub::instance();
    LoadNewDataFrameMessage msg;
    ps->publish(msg);
}

void WorkspaceTree::createGroupAction() {
    // create a new file group
    FileGroupPtr newGroup = std::make_shared<FileGroup>("My Related Files");
    _workspace->addFileGroup(newGroup);
    addGroup(newGroup, true);
}

void WorkspaceTree::renameGroupAction() {
    const QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;

    QTreeWidgetItem* item = sel.at(0);
    if (item == nullptr) return;

    // only group nodes are renameable this way - groupRenamed() silently no-ops on anything
    // else, but without this check the wrong item would still be left permanently editable
    const WorkspaceTreeItem* workspaceItem = dynamic_cast<WorkspaceTreeItem*>(item);
    if (workspaceItem == nullptr || workspaceItem->workSpaceData().nodeId != NODE_GROUP) return;

    // Connect to itemChanged signal to handle rename after editing
    connect(this, &QTreeWidget::itemChanged, this, &WorkspaceTree::groupRenamed, Qt::UniqueConnection);

    item->setFlags(item->flags() | Qt::ItemIsEditable);
    editItem(item, 0);
}

void WorkspaceTree::deleteGroupAction() const {
    const QList<QTreeWidgetItem*> sel = selectedItems();
    if (sel.isEmpty()) return;
    QTreeWidgetItem* item = sel.at(0);
    if (item == nullptr) return;
    WorkspaceTreeItem* groupItem = dynamic_cast<WorkspaceTreeItem*>(item);
    if (groupItem != nullptr) {
        WorkspaceTreeData meta = groupItem->workSpaceData();
        _workspace->deleteFileGroup(meta.itemObjectId);
        QTreeWidgetItem* parentItem = groupItem->parent();
        if (parentItem != nullptr) parentItem->removeChild(groupItem);
        deleteItemTree(groupItem);
    }
}

// TODO create a transform - the "Create Transform" menu entry is wired up but nothing is created yet
void WorkspaceTree::createTransformAction() {
}

}  // namespace dtp
