#include "WorkspaceTree.h"

#include <qdrag.h>
#include <QGuiApplication>
#include <QPalette>
#include <QTreeWidgetItemIterator>
#include <spdlog/sinks/basic_file_sink.h>

#include "WorkspaceNode.h"
#include "WorkspaceTreeItem.h"
#include "core/PubSub.h"
#include "io/Directory.h"
#include "math/Color.h"
#include "model/ThemeUpdatedMessage.h"
#include "model/Report.h"
#include "model/ReportCreatedMessage.h"
#include "model/RenameMessage.h"
#include "model/ReportMessage.h"
#include "model/Script.h"
#include "model/ScriptMessage.h"
#include "model/WorkspaceMessage.h"

namespace dtp {

// labels for the top-level tree items created in initTree
static constexpr std::string_view WORKSPACE_LABEL = "My Workspace";
static constexpr std::string_view FILES_LABEL = "Files";
static constexpr std::string_view GROUPS_LABEL = "Groups";
static constexpr std::string_view REPORTS_LABEL = "Reports";
static constexpr std::string_view SCRIPTS_LABEL = "Scripts";

static auto logger = spdlog::basic_logger_mt("WorkspaceTree", LOG_FILE());

// icon for a node type; dark selects the *_dark variant drawn for dark theme backgrounds
static QIcon nodeIcon(size32 nodeType, bool dark) {
    const char* name = "dataframe";  // NODE_DATAFRAME, NODE_GROUP_DATAFRAME
    switch (nodeType) {
        case NODE_WORKSPACE: name = "workspace"; break;
        case NODE_DATAFRAME_ALL: name = "dataframes"; break;
        case NODE_GROUP_ALL: name = "groups"; break;
        case NODE_GROUP: name = "group"; break;
        case NODE_REPORT_ALL: name = "reports"; break;
        case NODE_REPORT: name = "report"; break;
        case NODE_SCRIPT_ALL: name = "scripts"; break;
        case NODE_SCRIPT: name = "script"; break;
        default: break;
    }
    return QIcon(QString(":/image/%1%2.png").arg(name, dark ? "_dark" : ""));
}

// a theme without a known background uses what the tree shows when the stylesheet doesn't set one
static bool isDarkTheme(const ThemePtr& theme) {
    QColor background = theme ? theme->background() : QColor();
    if (!background.isValid() && qobject_cast<QGuiApplication*>(QCoreApplication::instance()) != nullptr)
        background = QGuiApplication::palette().color(QPalette::Base);
    if (!background.isValid()) return false;
    return isDarkBackground(Rgb{background.red(), background.green(), background.blue()});
}

WorkspaceTree::WorkspaceTree(QWidget* parent) : QTreeWidget(parent) {
    setDragDropMode(InternalMove);
    initTree();

    connect(this, &QTreeWidget::itemChanged, this, &WorkspaceTree::itemEdited);
    connect(this, &QWidget::customContextMenuRequested, this, &WorkspaceTree::showContextMenu);

    PubSub::instance()->subscribe(WorkspaceDeletedMessage::typeID, this);
    PubSub::instance()->subscribe(ReportCreatedMessage::typeID, this);
    PubSub::instance()->subscribe(ScriptCreatedMessage::typeID, this);
    PubSub::instance()->subscribe(RenameMessage::typeID, this);
    PubSub::instance()->subscribe(ThemeUpdatedMessage::typeID, this);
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

    _scripts = new WorkspaceTreeItem();
    _scripts->disableDrag();

    _root->setChildIndicatorPolicy(QTreeWidgetItem::ShowIndicator);

    _transforms = new WorkspaceTreeItem();
    _transforms->disableDrag();

    setIndentation(10);
    clear();
    addTopLevelItem(_root);

    QFont mainFont = QFont();
    mainFont.setBold(true);

    // workspace item
    _root->setText(0, QString::fromUtf8(WORKSPACE_LABEL));
    _root->setFont(0, mainFont);
    _root->setToolTip(0, "Workspace is a collection of related files and data frames");
    QIcon iconWorkspace = QIcon(":/image/workspace.png");
    _root->setIcon(0, iconWorkspace);

    // files items
    _dataFrames->setText(0, QString::fromUtf8(FILES_LABEL));
    _dataFrames->setToolTip(0, "All loaded files");
    _dataFrames->setFont(0, mainFont);

    QIcon iconFiles = QIcon(":/image/dataframes.png");
    _dataFrames->setIcon(0, iconFiles);

    _dataFrames->setWorkspaceData(NODE_DATAFRAME_ALL, NO_ID);
    _root->addChild(_dataFrames);

    // groups item
    _groups->setText(0, QString::fromUtf8(GROUPS_LABEL));
    _groups->setToolTip(0, "Group files into logical categories");
    _groups->setFont(0, mainFont);
    QIcon iconGroups = QIcon(":/image/groups.png");
    _groups->setIcon(0, iconGroups);

    _groups->setWorkspaceData(NODE_GROUP_ALL, NO_ID);
    _root->addChild(_groups);

    // reports item
    _reports->setText(0, QString::fromUtf8(REPORTS_LABEL));
    _reports->setToolTip(0, "Reports on Data Files");
    _reports->setFont(0, mainFont);
    QIcon iconReports = QIcon(":/image/reports.png");
    _reports->setIcon(0, iconReports);

    _reports->setWorkspaceData(NODE_REPORT_ALL, NO_ID);
    _root->addChild(_reports);

    // scripts item
    _scripts->setText(0, QString::fromUtf8(SCRIPTS_LABEL));
    _scripts->setToolTip(0, "Summary Scripts");
    _scripts->setFont(0, mainFont);
    QIcon iconScripts = QIcon(":/image/scripts.png");
    _scripts->setIcon(0, iconScripts);

    _scripts->setWorkspaceData(NODE_SCRIPT_ALL, NO_ID);
    _root->addChild(_scripts);

    // transforms
    // _transforms->setText(0, "Transforms");
    // _transforms->setWorkspaceData(NODE_TRANSFORM_ALL, NO_ID);
    // _root->addChild(_transforms);

    _root->setExpanded(true);
    _dataFrames->setExpanded(true);
}

void WorkspaceTree::handleMessage(Message& msg) {
    switch (msg.id()) {
        case WorkspaceDeletedMessage::typeID: {
            removeWorkspace();
            break;
        }
        case ReportCreatedMessage::typeID: {
            const ReportCreatedMessage& dm = dynamic_cast<const ReportCreatedMessage&>(msg);
            addReport(dm.dataFrame(), dm.report());
            break;
        }
        case ScriptCreatedMessage::typeID: {
            const ScriptCreatedMessage& sm = dynamic_cast<const ScriptCreatedMessage&>(msg);
            addScript(sm.dataFrame(), sm.script());
            break;
        }
        case RenameMessage::typeID: {
            const RenameMessage& rm = dynamic_cast<const RenameMessage&>(msg);
            setDocumentName(rm.document(), rm.newName());
            break;
        }
        case ThemeUpdatedMessage::typeID: {
            const ThemeUpdatedMessage& tm = dynamic_cast<const ThemeUpdatedMessage&>(msg);
            const bool dark = isDarkTheme(tm.theme());
            if (dark == _darkIcons) break;
            _darkIcons = dark;
            updateIcons();
            break;
        }
    }
}

void WorkspaceTree::updateIcons() const {
    // the root has no node type until setWorkspace
    _root->setIcon(0, nodeIcon(NODE_WORKSPACE, _darkIcons));
    for (QTreeWidgetItemIterator it(_root); *it; ++it) {
        if (*it == _root) continue;
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(*it);
        if (node == nullptr) continue;
        node->setIcon(0, nodeIcon(node->nodeID(), _darkIcons));
    }
}

// ~QTreeWidgetItem deletes its own children, so a group's dataframe nodes go with it
void WorkspaceTree::removeWorkspace() {
    // row removal closes an open editor without calling closeEditor(), so drop a pointer to a group about to be deleted
    if (_editing != _root) _editing = nullptr;
    qDeleteAll(_dataFrames->takeChildren());
    qDeleteAll(_groups->takeChildren());
    qDeleteAll(_reports->takeChildren());
    qDeleteAll(_scripts->takeChildren());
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
        const Id dataFrameId = reportDataFrameId(report);
        const DataFramePtr df = w->getDataFrame(dataFrameId);
        if (df == nullptr) {
            logger->warn("Report {} not added to tree: dataframe [{}] not in workspace {}", reportId(report), dataFrameId, w->name());
            continue;
        }
        addReportItem(df, report);
    }
    _reports->sortChildren(0, Qt::AscendingOrder);
    if (_reports->childCount() > 0) _reports->setExpanded(true);

    // add saved scripts, same as reports
    for (const TextDocumentPtr& script : w->allScripts()) {
        const Id dataFrameId = scriptDataFrameId(script);
        const DataFramePtr df = w->getDataFrame(dataFrameId);
        if (df == nullptr) {
            logger->warn("Script not added to tree: dataframe [{}] not in workspace {}", dataFrameId, w->name());
            continue;
        }
        addScriptItem(df, script);
    }
    _scripts->sortChildren(0, Qt::AscendingOrder);
    if (_scripts->childCount() > 0) _scripts->setExpanded(true);
}

// Leaf node (dataframe/report) common setup: no children, no drops, name and document icon.
// The caller sets the workspace data and attaches it to its parent.
static WorkspaceTreeItem* makeLeafItem(size16 nodeType, const std::string& name, bool dark) {
    WorkspaceTreeItem* item = new WorkspaceTreeItem();  // QT should destroy
    item->setFlags((item->flags() & ~Qt::ItemIsDropEnabled) | Qt::ItemNeverHasChildren);
    item->setText(0, name.c_str());
    item->setIcon(0, nodeIcon(nodeType, dark));
    return item;
}

// report/script label: the document title once renamed, otherwise the dataframe name
static std::string documentLabel(const DataFramePtr& dataFrame, const TextDocumentPtr& document) {
    const QString title = document->metaInformation(QTextDocument::DocumentTitle);
    return title.isEmpty() ? dataFrame->name() : title.toStdString();
}

void WorkspaceTree::addDataFrame(const DataFramePtr& dataFrame) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(NODE_DATAFRAME, dataFrame->name(), _darkIcons);
    frameItem->setWorkspaceData(NODE_DATAFRAME, dataFrame->id());
    _dataFrames->addChild(frameItem);
    _dataFrames->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
}

WorkspaceTreeItemRawPtr WorkspaceTree::addReportItem(const DataFramePtr& dataFrame, const TextDocumentPtr& report) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(NODE_REPORT, documentLabel(dataFrame, report), _darkIcons);
    frameItem->setWorkspaceDocument(NODE_REPORT, dataFrame->id(), report);
    _reports->addChild(frameItem);
    return frameItem;
}

void WorkspaceTree::addReport(const DataFramePtr& dataFrame, const TextDocumentPtr& report) {
    const WorkspaceTreeItemRawPtr frameItem = addReportItem(dataFrame, report);
    _reports->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
    _reports->setExpanded(true);
    selectionModel()->clearSelection();
    frameItem->setSelected(true);
}

WorkspaceTreeItemRawPtr WorkspaceTree::addScriptItem(const DataFramePtr& dataFrame, const TextDocumentPtr& script) const {
    WorkspaceTreeItem* frameItem = makeLeafItem(NODE_SCRIPT, documentLabel(dataFrame, script), _darkIcons);
    frameItem->setWorkspaceDocument(NODE_SCRIPT, dataFrame->id(), script);
    _scripts->addChild(frameItem);
    return frameItem;
}

void WorkspaceTree::addScript(const DataFramePtr& dataFrame, const TextDocumentPtr& script) const {
    const WorkspaceTreeItemRawPtr frameItem = addScriptItem(dataFrame, script);
    _scripts->sortChildren(0, Qt::AscendingOrder);  // sort alphabetically by name every time a new one added
    _scripts->setExpanded(true);
    selectionModel()->clearSelection();
    frameItem->setSelected(true);
}

void WorkspaceTree::removeReport(const TextDocumentPtr& report) const {
    for (int i = _reports->childCount() - 1; i >= 0; --i) {
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(_reports->child(i));
        if (node == nullptr || node->document() != report) continue;
        delete node;  // ~QTreeWidgetItem detaches it from parent
    }
}

void WorkspaceTree::removeScript(const TextDocumentPtr& script) const {
    for (int i = _scripts->childCount() - 1; i >= 0; --i) {
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(_scripts->child(i));
        if (node == nullptr || node->document() != script) continue;
        delete node;  // ~QTreeWidgetItem detaches it from parent
    }
}

void WorkspaceTree::setDocumentName(const TextDocumentPtr& document, const std::string& name) const {
    if (document == nullptr) return;
    for (const WorkspaceTreeItemRawPtr parent : {_reports, _scripts}) {
        for (int i = 0; i < parent->childCount(); ++i) {
            const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(parent->child(i));
            if (node == nullptr || node->document() != document) continue;
            node->setText(0, QString::fromStdString(name));
            parent->sortChildren(0, Qt::AscendingOrder);
            return;
        }
    }
}

void WorkspaceTree::addDataFrameToGroup(const DataFramePtr& dataFrame, const WorkspaceTreeItemRawPtr& groupNode) {
    // static, so the icon set comes from the tree holding the group (light if it is not in one)
    const WorkspaceTree* tree = dynamic_cast<const WorkspaceTree*>(groupNode->treeWidget());
    const bool dark = tree != nullptr && tree->_darkIcons;
    WorkspaceTreeItem* frameItem = makeLeafItem(NODE_GROUP_DATAFRAME, dataFrame->name(), dark);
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
    QIcon groupIcon = nodeIcon(NODE_GROUP, _darkIcons);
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

void WorkspaceTree::removeGroup(const Id& groupId) {
    // row removal closes an open editor without calling closeEditor(), so drop the pointer if it is this group
    if (_editing != nullptr && _editing != _root && _editing->workSpaceData().itemObjectId == groupId) _editing = nullptr;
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
void WorkspaceTree::deleteNodes(const QTreeWidgetItem* parent, unsigned nodeId, const Id& objectId) {
    for (int i = parent->childCount() - 1; i >= 0; --i) {
        const WorkspaceTreeItemRawPtr node = dynamic_cast<WorkspaceTreeItemRawPtr>(parent->child(i));
        if (node == nullptr) continue;
        const WorkspaceTreeData data = node->workSpaceData();
        if (data.nodeId != nodeId || data.itemObjectId != objectId) continue;
        delete node;  // ~QTreeWidgetItem detaches it from parent and deletes its children
    }
}

void WorkspaceTree::selectTreeItem(const std::string& label) const {
    selectionModel()->clearSelection();
    // only the Files node - group and report leaves carry the same dataframe name
    const QString text = QString::fromStdString(label);
    for (int i = 0; i < _dataFrames->childCount(); ++i) {
        QTreeWidgetItem* item = _dataFrames->child(i);
        if (item->text(0) != text) continue;
        item->setSelected(true);
        return;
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
    // only the workspace and group nodes are renameable
    const unsigned nodeId = item->workSpaceData().nodeId;
    if (nodeId != NODE_WORKSPACE && nodeId != NODE_GROUP) return;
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

WorkspaceTreeItemRawPtr WorkspaceTree::scriptsItem() const {
    return _scripts;
}

WorkspaceTreeItemRawPtr WorkspaceTree::transformsItem() const {
    return _transforms;
}

WorkspaceTreeItemRawPtr WorkspaceTree::editingItem() const {
    return _editing;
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
        case NODE_REPORT: {
            const Id dataframeId = item->dataFrameId();
            connect(menu->addAction("Generate R script"), &QAction::triggered, this,
                    [dataframeId, this] { emit generateScriptRequested(dataframeId, api::ScriptLanguage::R); });
            connect(menu->addAction("Generate Python script"), &QAction::triggered, this,
                    [dataframeId, this] { emit generateScriptRequested(dataframeId, api::ScriptLanguage::Python); });

            const TextDocumentPtr document = item->document();
            connect(menu->addAction("Save To File"), &QAction::triggered, this, [document] {
                SaveReportMessage msg(document);
                PubSub::instance()->publish(msg);
            });
            const std::string label = item->text(0).toStdString();
            connect(menu->addAction("Rename"), &QAction::triggered, this, [this, document, label] { emit renameDocumentRequested(document, label); });
            menu->addSeparator();
            connect(menu->addAction("Delete"), &QAction::triggered, this, [document] {
                DeleteReportMessage msg(document);
                PubSub::instance()->publish(msg);
            });
            break;
        }
        case NODE_SCRIPT: {
            const TextDocumentPtr document = item->document();
            connect(menu->addAction("Save To File"), &QAction::triggered, this, [document] {
                SaveScriptMessage msg(document);
                PubSub::instance()->publish(msg);
            });
            const std::string label = item->text(0).toStdString();
            connect(menu->addAction("Rename"), &QAction::triggered, this, [this, document, label] { emit renameDocumentRequested(document, label); });
            menu->addSeparator();
            connect(menu->addAction("Delete"), &QAction::triggered, this, [document] {
                DeleteScriptMessage msg(document);
                PubSub::instance()->publish(msg);
            });
            break;
        }
        default:
            return nullptr;
    }
    return menu;
}

}  // namespace dtp
