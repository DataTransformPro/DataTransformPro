#include <catch2/catch_test_macros.hpp>

#include <QLineEdit>
#include <QMenu>

#include "../../helper/ApplicationHelper.h"
#include "../../helper/PreferenceHelper.h"
#include "core/ISubscriber.h"
#include "core/PubSub.h"
#include "default/DefaultTheme.h"
#include "model/FileGroup.h"
#include "model/RenameMessage.h"
#include "model/Report.h"
#include "model/ReportMessage.h"
#include "model/ThemeUpdatedMessage.h"
#include "model/Workspace.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameMessage.h"
#include "qt/PlatformStyle.h"
#include "qt/tree/WorkspaceNode.h"
#include "qt/tree/WorkspaceTree.h"

using namespace dtp;

namespace {

DataFramePtr makeDataFrame(const std::string& name) {
    return std::make_shared<DataFrame>(name, standardPreferences());
}

WorkspacePtr makeWorkspace(const std::string& name) {
    return std::make_shared<Workspace>(generateId("w"), name);
}

// true if the node shows the :/image/<name>[_dark].png icon - QIcon keeps no file name, so compare pixels
bool hasIcon(const QTreeWidgetItem* item, const std::string& name, bool dark) {
    const std::string resource = ":/image/" + name + (dark ? "_dark" : "") + ".png";
    const QImage expected = QIcon(QString::fromStdString(resource)).pixmap(16, 16).toImage();
    return item != nullptr && !expected.isNull() && item->icon(0).pixmap(16, 16).toImage() == expected;
}

void publishTheme(const ThemePtr& theme) {
    ThemeUpdatedMessage msg(theme);
    PubSub::instance()->publish(msg);
}

// one node of every type: dataframe, group with a dataframe, report
void addOneOfEachNode(WorkspaceTree& tree) {
    const DataFramePtr df = makeDataFrame("orders");
    tree.addDataFrame(df);
    tree.addGroup(std::make_shared<FileGroup>("Group A"), false);
    WorkspaceTree::addDataFrameToGroup(df, dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0)));
    tree.addReport(df, std::make_shared<QTextDocument>("report"));
}

// every node shows the light or dark icon for its type
void requireIcons(const WorkspaceTree& tree, bool dark) {
    REQUIRE(hasIcon(tree.rootItem(), "workspace", dark));
    REQUIRE(hasIcon(tree.dataFramesItem(), "dataframes", dark));
    REQUIRE(hasIcon(tree.dataFramesItem()->child(0), "dataframe", dark));
    REQUIRE(hasIcon(tree.groupsItem(), "groups", dark));
    REQUIRE(hasIcon(tree.groupsItem()->child(0), "group", dark));
    REQUIRE(hasIcon(tree.groupsItem()->child(0)->child(0), "dataframe", dark));
    REQUIRE(hasIcon(tree.reportsItem(), "reports", dark));
    REQUIRE(hasIcon(tree.reportsItem()->child(0), "report", dark));
}

}  // namespace

TEST_CASE("WorkspaceTree constructor builds Files/Groups/Reports", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;

    REQUIRE(tree.rootItem() != nullptr);
    REQUIRE(tree.rootItem()->childCount() == 3);
    REQUIRE(tree.dataFramesItem()->text(0).toStdString() == "Files");
    REQUIRE(tree.groupsItem()->text(0).toStdString() == "Groups");
    REQUIRE(tree.reportsItem()->text(0).toStdString() == "Reports");
    REQUIRE(tree.dataFramesItem()->workSpaceData().nodeId == NODE_DATAFRAME_ALL);
    REQUIRE(tree.groupsItem()->workSpaceData().nodeId == NODE_GROUP_ALL);
    REQUIRE(tree.reportsItem()->workSpaceData().nodeId == NODE_REPORT_ALL);
}

TEST_CASE("WorkspaceTree addDataFrame adds a child under the Files item", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("customers");

    tree.addDataFrame(df);

    const WorkspaceTreeItemRawPtr filesNode = tree.dataFramesItem();
    REQUIRE(filesNode->childCount() == 1);

    const WorkspaceTreeItemRawPtr child = dynamic_cast<WorkspaceTreeItemRawPtr>(filesNode->child(0));
    REQUIRE(child != nullptr);
    REQUIRE(child->text(0).toStdString() == "customers");

    const WorkspaceTreeData data = child->workSpaceData();
    REQUIRE(data.nodeId == NODE_DATAFRAME);
    REQUIRE(data.itemObjectId == df->id());
}

TEST_CASE("WorkspaceTree addReport adds a child node under the Reports item", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("nightly summary");
    TextDocumentPtr report = std::make_shared<QTextDocument>("report body");

    tree.addReport(df, report);

    const WorkspaceTreeItemRawPtr reportsNode = tree.reportsItem();
    REQUIRE(reportsNode->childCount() == 1);

    const WorkspaceTreeItemRawPtr child = dynamic_cast<WorkspaceTreeItemRawPtr>(reportsNode->child(0));
    REQUIRE(child != nullptr);
    REQUIRE(child->text(0).toStdString() == "nightly summary");
    REQUIRE(child->workSpaceData().nodeId == NODE_REPORT);
    REQUIRE(child->dataFrameId() == df->id());
    REQUIRE_FALSE(child->workSpaceData().itemObjectId.empty());
    REQUIRE(child->workSpaceData().itemObjectId != df->id());
    REQUIRE(child->document() == report);
}

TEST_CASE("WorkspaceTree addReport gives distinct ids per report", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    tree.addReport(df, std::make_shared<QTextDocument>("first"));
    tree.addReport(df, std::make_shared<QTextDocument>("second"));

    const WorkspaceTreeItemRawPtr reportsNode = tree.reportsItem();
    REQUIRE(reportsNode->childCount() == 2);
    const WorkspaceTreeItemRawPtr first = dynamic_cast<WorkspaceTreeItemRawPtr>(reportsNode->child(0));
    const WorkspaceTreeItemRawPtr second = dynamic_cast<WorkspaceTreeItemRawPtr>(reportsNode->child(1));
    REQUIRE(first != nullptr);
    REQUIRE(second != nullptr);
    REQUIRE(first->dataFrameId() == df->id());
    REQUIRE(second->dataFrameId() == df->id());
    REQUIRE(first->workSpaceData().itemObjectId != second->workSpaceData().itemObjectId);
}

TEST_CASE("WorkspaceTree addDataFrameToGroup adds a node under the group", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr group = std::make_shared<FileGroup>("Group A");
    tree.addGroup(group, false);
    WorkspaceTreeItemRawPtr groupNode = tree.groupsItem()->child(0) ? dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0)) : nullptr;
    REQUIRE(groupNode != nullptr);

    DataFramePtr df = makeDataFrame("orders");
    WorkspaceTree::addDataFrameToGroup(df, groupNode);

    REQUIRE(groupNode->childCount() == 1);
    const WorkspaceTreeItemRawPtr child = dynamic_cast<WorkspaceTreeItemRawPtr>(groupNode->child(0));
    REQUIRE(child != nullptr);
    REQUIRE(child->text(0).toStdString() == "orders");
    REQUIRE(child->workSpaceData().nodeId == NODE_GROUP_DATAFRAME);
    REQUIRE(child->workSpaceData().itemObjectId == df->id());
}

TEST_CASE("WorkspaceTree addGroup adds a group node with its dataframes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr group = std::make_shared<FileGroup>("Group B");
    group->addDataFrame(makeDataFrame("orders"));
    group->addDataFrame(makeDataFrame("returns"));

    tree.addGroup(group, false);

    REQUIRE(tree.groupsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    REQUIRE(groupNode->text(0).toStdString() == "Group B");
    REQUIRE(groupNode->workSpaceData().nodeId == NODE_GROUP);
    REQUIRE(groupNode->workSpaceData().itemObjectId == group->id());
    REQUIRE(groupNode->childCount() == 2);
}

TEST_CASE("WorkspaceTree setWorkspace names the root and loads groups", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project X");
    FileGroupPtr group = std::make_shared<FileGroup>("Group C");
    ws->addFileGroup(group);

    tree.setWorkspace(ws);

    REQUIRE(tree.rootItem()->text(0).toStdString() == "Project X");
    const WorkspaceTreeData rootData = tree.rootItem()->workSpaceData();
    REQUIRE(rootData.nodeId == NODE_WORKSPACE);
    REQUIRE(rootData.itemObjectId == ws->id());
    REQUIRE(tree.groupsItem()->childCount() == 1);
    REQUIRE(tree.groupsItem()->isExpanded());
}

TEST_CASE("WorkspaceTree setWorkspace loads reports under their dataframe", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project R");
    DataFramePtr df = makeDataFrame("sales");
    ws->addDataFrame(df);
    TextDocumentPtr report = std::make_shared<QTextDocument>("report body");
    setReportId(*report, "r-1");
    setReportDataFrameId(*report, df->id());
    ws->addReport(report);

    tree.setWorkspace(ws);

    REQUIRE(tree.reportsItem()->childCount() == 1);
    REQUIRE(tree.reportsItem()->isExpanded());
    const WorkspaceTreeItemRawPtr reportNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(0));
    REQUIRE(reportNode != nullptr);
    REQUIRE(reportNode->text(0).toStdString() == "sales");
    REQUIRE(reportNode->workSpaceData().nodeId == NODE_REPORT);
    REQUIRE(reportNode->dataFrameId() == df->id());
    REQUIRE(reportNode->document() == report);
    // loading must not select the report, which would open its tab
    REQUIRE_FALSE(reportNode->isSelected());
}

TEST_CASE("WorkspaceTree setWorkspace skips reports with unknown dataframe", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project S");
    TextDocumentPtr orphan = std::make_shared<QTextDocument>("orphan");
    setReportId(*orphan, "r-orphan");
    setReportDataFrameId(*orphan, "missing-df");
    ws->addReport(orphan);
    TextDocumentPtr legacy = std::make_shared<QTextDocument>("legacy");  // saved before dataframe id was stored
    setReportId(*legacy, "r-legacy");
    ws->addReport(legacy);

    tree.setWorkspace(ws);

    REQUIRE(tree.reportsItem()->childCount() == 0);
}

TEST_CASE("WorkspaceTree removeWorkspace clears the Files and Groups nodes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project Y");
    FileGroupPtr group = std::make_shared<FileGroup>("Group D");
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(makeDataFrame("customers"));

    tree.removeWorkspace();

    REQUIRE(tree.dataFramesItem()->childCount() == 0);
    REQUIRE(tree.groupsItem()->childCount() == 0);
}

TEST_CASE("WorkspaceTree removes the workspace on WorkspaceDeletedMessage", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project Z");
    tree.setWorkspace(ws);
    tree.addDataFrame(makeDataFrame("customers"));
    REQUIRE(tree.dataFramesItem()->childCount() == 1);

    WorkspaceDeletedMessage msg(ws);
    PubSub::instance()->publish(msg);  // WorkspaceTree subscribes to this in its ctor

    REQUIRE(tree.dataFramesItem()->childCount() == 0);
}

TEST_CASE("WorkspaceTree selectTreeItem selects the node with the label", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addDataFrame(makeDataFrame("customers"));
    tree.addDataFrame(makeDataFrame("orders"));

    tree.selectTreeItem("orders");

    const WorkspaceTreeItemRawPtr ordersNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.dataFramesItem()->child(1));
    REQUIRE(ordersNode != nullptr);
    REQUIRE(ordersNode->text(0).toStdString() == "orders");
    REQUIRE(ordersNode->isSelected());

    const WorkspaceTreeItemRawPtr customersNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.dataFramesItem()->child(0));
    REQUIRE(customersNode != nullptr);
    REQUIRE_FALSE(customersNode->isSelected());
}

TEST_CASE("WorkspaceTree selectTreeItem picks only the Files node by name", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    tree.addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group A");
    group->addDataFrame(df);
    tree.addGroup(group, false);
    TextDocumentPtr report = std::make_shared<QTextDocument>("report body");
    tree.addReport(df, report);

    tree.selectTreeItem("orders");

    REQUIRE(tree.selectedItems().size() == 1);
    REQUIRE(tree.dataFramesItem()->child(0)->isSelected());
    REQUIRE_FALSE(tree.groupsItem()->child(0)->child(0)->isSelected());
    REQUIRE_FALSE(tree.reportsItem()->child(0)->isSelected());
}

TEST_CASE("WorkspaceTree selectTreeItem with unknown label clears selection", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addDataFrame(makeDataFrame("orders"));
    tree.selectTreeItem("orders");
    REQUIRE(tree.selectedItems().size() == 1);

    tree.selectTreeItem("missing");

    REQUIRE(tree.selectedItems().isEmpty());
}

TEST_CASE("WorkspaceTree editingItem tracks the item in the inline editor", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    REQUIRE(tree.editingItem() == nullptr);

    FileGroupPtr group = std::make_shared<FileGroup>("New Group");
    tree.addGroup(group, true);

    REQUIRE(tree.editingItem() != nullptr);
    REQUIRE(tree.editingItem() == tree.groupsItem()->child(0));

    // committing the edit stops editing
    tree.editingItem()->setText(0, "Named Group");
    REQUIRE(tree.editingItem() == nullptr);
}

// Row removal closes the editor without calling closeEditor(), so the tree must drop the pointer itself.
// A stale pointer is only dereferenced inside uninstrumented Qt (setFlags), which ASan cannot see, so
// these assert on editingItem() directly.
TEST_CASE("WorkspaceTree removeWorkspace while naming a group stops editing", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.setWorkspace(makeWorkspace("Project E"));
    tree.addGroup(std::make_shared<FileGroup>("New Group"), true);
    REQUIRE(tree.editingItem() != nullptr);

    tree.removeWorkspace();  // deletes the group node under the editor

    REQUIRE(tree.editingItem() == nullptr);
}

TEST_CASE("WorkspaceTree removeWorkspace mid-rename keeps editing the root", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.setWorkspace(makeWorkspace("Project F"));
    tree.renameWorkspace();
    REQUIRE(tree.editingItem() == tree.rootItem());

    tree.removeWorkspace();  // the root node is not deleted

    REQUIRE(tree.editingItem() == tree.rootItem());
}

TEST_CASE("WorkspaceTree removeGroup of the group being named stops editing", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr group = std::make_shared<FileGroup>("New Group");
    tree.addGroup(group, true);
    REQUIRE(tree.editingItem() != nullptr);

    tree.removeGroup(group->id());

    REQUIRE(tree.groupsItem()->childCount() == 0);
    REQUIRE(tree.editingItem() == nullptr);
}

TEST_CASE("WorkspaceTree removeGroup elsewhere keeps editing the new group", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr other = std::make_shared<FileGroup>("Other Group");
    tree.addGroup(other, false);
    FileGroupPtr named = std::make_shared<FileGroup>("New Group");
    tree.addGroup(named, true);
    const WorkspaceTreeItemRawPtr editing = tree.editingItem();
    REQUIRE(editing != nullptr);
    REQUIRE(editing->workSpaceData().itemObjectId == named->id());

    tree.removeGroup(other->id());

    REQUIRE(tree.editingItem() == editing);
}

TEST_CASE("WorkspaceTree removeWorkspace also clears the Reports node", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addReport(makeDataFrame("summary"), std::make_shared<QTextDocument>("report body"));

    tree.removeWorkspace();

    REQUIRE(tree.reportsItem()->childCount() == 0);
}

TEST_CASE("WorkspaceTree removeDataFrame removes it from Files and groups", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    DataFramePtr other = makeDataFrame("returns");
    FileGroupPtr groupA = std::make_shared<FileGroup>("Group A");
    groupA->addDataFrame(df);
    groupA->addDataFrame(other);
    FileGroupPtr groupB = std::make_shared<FileGroup>("Group B");
    groupB->addDataFrame(df);
    tree.addGroup(groupA, false);
    tree.addGroup(groupB, false);
    tree.addDataFrame(df);
    tree.addDataFrame(other);

    tree.removeDataFrame(df->id());

    REQUIRE(tree.dataFramesItem()->childCount() == 1);
    REQUIRE(tree.groupsItem()->child(0)->childCount() == 1);  // "returns" stays in Group A
    REQUIRE(tree.groupsItem()->child(1)->childCount() == 0);
}

TEST_CASE("WorkspaceTree group removals remove only the matching nodes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    FileGroupPtr groupA = std::make_shared<FileGroup>("Group A");
    groupA->addDataFrame(df);
    FileGroupPtr groupB = std::make_shared<FileGroup>("Group B");
    groupB->addDataFrame(df);
    tree.addGroup(groupA, false);
    tree.addGroup(groupB, false);

    tree.removeDataFrameFromGroup(df->id(), groupA->id());
    REQUIRE(tree.groupsItem()->child(0)->childCount() == 0);
    REQUIRE(tree.groupsItem()->child(1)->childCount() == 1);

    tree.removeGroup(groupA->id());
    REQUIRE(tree.groupsItem()->childCount() == 1);
    REQUIRE(tree.groupsItem()->child(0)->text(0).toStdString() == "Group B");
}

TEST_CASE("WorkspaceTree addDataFrameToGroup by id adds to matching group", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr group = std::make_shared<FileGroup>("Group A");
    tree.addGroup(group, false);

    tree.addDataFrameToGroup(makeDataFrame("orders"), group->id());
    tree.addDataFrameToGroup(makeDataFrame("orders"), "unknown-group");  // ignored

    REQUIRE(tree.groupsItem()->child(0)->childCount() == 1);
}

TEST_CASE("WorkspaceTree renameWorkspace emits workspaceRenameCommitted", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.setWorkspace(makeWorkspace("Old Name"));
    std::vector<std::string> names;
    QObject::connect(&tree, &WorkspaceTree::workspaceRenameCommitted, [&names](const std::string& n) { names.push_back(n); });

    tree.renameWorkspace();  // marks the root item editable and opens the inline editor
    REQUIRE(names.empty());  // making the item editable is not a commit
    tree.rootItem()->setText(0, "New Name");

    REQUIRE(names == std::vector<std::string>{"New Name"});
    REQUIRE((tree.rootItem()->flags() & Qt::ItemIsEditable) == 0);

    // once committed, later text changes are not treated as edits
    tree.rootItem()->setText(0, "Something Else");
    REQUIRE(names.size() == 1);
}

TEST_CASE("WorkspaceTree renameGroup emits groupRenameCommitted with id", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    FileGroupPtr group = std::make_shared<FileGroup>("Group Old Name");
    tree.addGroup(group, false);
    Id renamedId;
    std::string renamedTo;
    QObject::connect(&tree, &WorkspaceTree::groupRenameCommitted, [&](const Id& id, const std::string& n) {
        renamedId = id;
        renamedTo = n;
    });

    WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    tree.renameGroup(groupNode);
    groupNode->setText(0, "Group New Name");

    REQUIRE(renamedId == group->id());
    REQUIRE(renamedTo == "Group New Name");
    REQUIRE((groupNode->flags() & Qt::ItemIsEditable) == 0);
}

TEST_CASE("WorkspaceTree renameGroup ignores non-group nodes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addDataFrame(makeDataFrame("orders"));
    QTreeWidgetItem* dfNode = tree.dataFramesItem()->child(0);

    tree.renameGroup(dfNode);

    REQUIRE((dfNode->flags() & Qt::ItemIsEditable) == 0);
}

namespace {

// records the report document of every SaveReportMessage / DeleteReportMessage published while alive
class ReportMessageRecorder : public ISubscriber {
   public:
    std::vector<std::pair<std::string, TextDocumentPtr>> calls;

    ReportMessageRecorder() {
        PubSub::instance()->subscribe(SaveReportMessage::typeID, this);
        PubSub::instance()->subscribe(DeleteReportMessage::typeID, this);
    }

    ~ReportMessageRecorder() override {
        PubSub::instance()->unsubscribeAll(this);
    }

    void handleMessage(Message& msg) override {
        if (msg.id() == SaveReportMessage::typeID) calls.emplace_back("save", dynamic_cast<const SaveReportMessage&>(msg).report());
        if (msg.id() == DeleteReportMessage::typeID) calls.emplace_back("delete", dynamic_cast<const DeleteReportMessage&>(msg).report());
    }

    ReportMessageRecorder(const ReportMessageRecorder&) = delete;

    ReportMessageRecorder(ReportMessageRecorder&&) = delete;

    ReportMessageRecorder& operator=(const ReportMessageRecorder&) = delete;

    ReportMessageRecorder& operator=(ReportMessageRecorder&&) = delete;
};

// builds the context menu for item and triggers the action with the given text
void triggerMenuAction(WorkspaceTree& tree, QTreeWidgetItem* item, const QString& text) {
    const std::unique_ptr<QMenu> menu = tree.buildContextMenu(tree.visualItemRect(item).center());
    REQUIRE(menu != nullptr);
    for (QAction* action : menu->actions()) {
        if (action->text() == text) {
            action->trigger();
            return;
        }
    }
    FAIL("context menu action not found: " << text.toStdString());
}

QStringList menuActionTexts(WorkspaceTree& tree, QTreeWidgetItem* item) {
    QStringList texts;
    const std::unique_ptr<QMenu> menu = tree.buildContextMenu(tree.visualItemRect(item).center());
    if (menu == nullptr) return texts;
    for (const QAction* action : menu->actions()) texts << action->text();
    return texts;
}

}  // namespace

TEST_CASE("WorkspaceTree buildContextMenu lists actions for each node type", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    DataFramePtr df = makeDataFrame("orders");
    FileGroupPtr group = std::make_shared<FileGroup>("Group G");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(df);
    tree.addReport(df, std::make_shared<QTextDocument>("report body"));
    tree.reportsItem()->setExpanded(true);
    tree.groupsItem()->child(0)->setExpanded(true);  // child rows have no visual rect while collapsed
    tree.show();
    QApplication::processEvents();

    REQUIRE(menuActionTexts(tree, tree.rootItem()) == QStringList{"Rename Workspace"});
    REQUIRE(menuActionTexts(tree, tree.dataFramesItem()) == QStringList{"Load Data Frame"});
    REQUIRE(menuActionTexts(tree, tree.groupsItem()) == QStringList{"Create Group"});
    // separators are actions with empty text
    REQUIRE(menuActionTexts(tree, tree.groupsItem()->child(0)) == QStringList{"Rename Group", "", "Delete Group"});
    REQUIRE(menuActionTexts(tree, tree.dataFramesItem()->child(0)) == QStringList{"Generate Report", "", "Delete"});
    REQUIRE(menuActionTexts(tree, tree.groupsItem()->child(0)->child(0)) == QStringList{"Remove From Group"});
    REQUIRE(tree.buildContextMenu(tree.visualItemRect(tree.reportsItem()).center()) == nullptr);
    tree.hide();
}

TEST_CASE("WorkspaceTree context menu actions emit requests with object ids", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    DataFramePtr df = makeDataFrame("orders");
    FileGroupPtr group = std::make_shared<FileGroup>("Group G");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(df);
    tree.groupsItem()->child(0)->setExpanded(true);
    tree.show();
    QApplication::processEvents();

    std::vector<std::string> calls;
    QObject::connect(&tree, &WorkspaceTree::loadDataFrameRequested, [&] { calls.push_back("load"); });
    QObject::connect(&tree, &WorkspaceTree::createGroupRequested, [&] { calls.push_back("createGroup"); });
    QObject::connect(&tree, &WorkspaceTree::deleteGroupRequested, [&](const Id& g) { calls.push_back("deleteGroup:" + g); });
    QObject::connect(&tree, &WorkspaceTree::generateReportRequested, [&](const Id& d) { calls.push_back("report:" + d); });
    QObject::connect(&tree, &WorkspaceTree::deleteDataFrameRequested, [&](const Id& d) { calls.push_back("deleteDf:" + d); });
    QObject::connect(&tree, &WorkspaceTree::removeDataFrameFromGroupRequested,
                     [&](const Id& d, const Id& g) { calls.push_back("removeFromGroup:" + d + ":" + g); });

    triggerMenuAction(tree, tree.dataFramesItem(), "Load Data Frame");
    triggerMenuAction(tree, tree.groupsItem(), "Create Group");
    triggerMenuAction(tree, tree.groupsItem()->child(0), "Delete Group");
    triggerMenuAction(tree, tree.dataFramesItem()->child(0), "Generate Report");
    triggerMenuAction(tree, tree.dataFramesItem()->child(0), "Delete");
    triggerMenuAction(tree, tree.groupsItem()->child(0)->child(0), "Remove From Group");

    const std::vector<std::string> expected{
        "load", "createGroup", "deleteGroup:" + group->id(), "report:" + df->id(), "deleteDf:" + df->id(), "removeFromGroup:" + df->id() + ":" + group->id()};
    REQUIRE(calls == expected);
    // the tree only asks - it never changes the model or its own nodes
    REQUIRE(ws->groupCount() == 1);
    REQUIRE(tree.dataFramesItem()->childCount() == 1);
    REQUIRE(tree.groupsItem()->child(0)->childCount() == 1);
    tree.hide();
}

TEST_CASE("WorkspaceTree buildContextMenu lists actions for report nodes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addReport(makeDataFrame("orders"), std::make_shared<QTextDocument>("report body"));  // expands the Reports node
    tree.show();
    QApplication::processEvents();

    // separators are actions with empty text
    REQUIRE(menuActionTexts(tree, tree.reportsItem()->child(0)) ==
            QStringList{"Save To File", "Rename", "", "Delete"});
    tree.hide();
}

TEST_CASE("WorkspaceTree report menu actions publish save/delete messages", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    TextDocumentPtr first = std::make_shared<QTextDocument>("first");
    TextDocumentPtr second = std::make_shared<QTextDocument>("second");
    tree.addReport(makeDataFrame("orders"), first);
    tree.addReport(makeDataFrame("products"), second);
    tree.show();
    QApplication::processEvents();

    ReportMessageRecorder recorder;

    // children are sorted by name: orders, products
    triggerMenuAction(tree, tree.reportsItem()->child(0), "Save To File");
    triggerMenuAction(tree, tree.reportsItem()->child(1), "Delete");

    REQUIRE(recorder.calls.size() == 2);
    REQUIRE(recorder.calls[0].first == "save");
    REQUIRE(recorder.calls[0].second == first);
    REQUIRE(recorder.calls[1].first == "delete");
    REQUIRE(recorder.calls[1].second == second);
    // the tree only publishes - FileController removes the node
    REQUIRE(tree.reportsItem()->childCount() == 2);
    tree.hide();
}

TEST_CASE("WorkspaceTree removeReport removes only that document's node", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    TextDocumentPtr first = std::make_shared<QTextDocument>("first");
    TextDocumentPtr second = std::make_shared<QTextDocument>("second");
    tree.addReport(df, first);
    tree.addReport(df, second);

    tree.removeReport(first);

    REQUIRE(tree.reportsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr remaining = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(0));
    REQUIRE(remaining != nullptr);
    REQUIRE(remaining->document() == second);

    tree.removeReport(std::make_shared<QTextDocument>("unknown"));  // not in the tree - no-op
    REQUIRE(tree.reportsItem()->childCount() == 1);
}

TEST_CASE("WorkspaceTree Rename Workspace menu opens the inline editor", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.setWorkspace(makeWorkspace("Project"));
    tree.show();
    QApplication::processEvents();

    triggerMenuAction(tree, tree.rootItem(), "Rename Workspace");

    REQUIRE((tree.rootItem()->flags() & Qt::ItemIsEditable) != 0);
    tree.hide();
}

TEST_CASE("WorkspaceTree context menu Rename Group opens the inline editor", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    ws->addFileGroup(std::make_shared<FileGroup>("Group G"));
    tree.setWorkspace(ws);
    tree.show();
    QApplication::processEvents();

    triggerMenuAction(tree, tree.groupsItem()->child(0), "Rename Group");

    REQUIRE((tree.groupsItem()->child(0)->flags() & Qt::ItemIsEditable) != 0);
    tree.hide();
}

TEST_CASE("WorkspaceTree report Rename emits renameDocumentRequested", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    TextDocumentPtr report = std::make_shared<QTextDocument>("report");
    tree.addReport(makeDataFrame("orders"), report);
    tree.show();
    QApplication::processEvents();

    std::vector<std::pair<TextDocumentPtr, std::string>> calls;
    QObject::connect(&tree, &WorkspaceTree::renameDocumentRequested,
                     [&](const TextDocumentPtr& doc, const std::string& name) { calls.emplace_back(doc, name); });

    triggerMenuAction(tree, tree.reportsItem()->child(0), "Rename");

    REQUIRE(calls.size() == 1);
    REQUIRE(calls[0].first == report);
    REQUIRE(calls[0].second == "orders");
    // the tree only asks - FileController renames the document
    REQUIRE(tree.reportsItem()->child(0)->text(0) == "orders");
    tree.hide();
}

TEST_CASE("WorkspaceTree labels report nodes with document title", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    TextDocumentPtr report = std::make_shared<QTextDocument>("report");
    report->setMetaInformation(QTextDocument::DocumentTitle, "Orders summary");
    tree.addReport(makeDataFrame("orders"), report);

    REQUIRE(tree.reportsItem()->child(0)->text(0) == "Orders summary");
}

TEST_CASE("WorkspaceTree RenameMessage relabels and re-sorts only that node", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    DataFramePtr df = makeDataFrame("orders");
    TextDocumentPtr first = std::make_shared<QTextDocument>("first");
    TextDocumentPtr second = std::make_shared<QTextDocument>("second");
    tree.addReport(df, first);
    tree.addReport(makeDataFrame("products"), second);

    RenameMessage msg(first, "", "zebra");
    PubSub::instance()->publish(msg);

    // sorted: products, zebra
    REQUIRE(tree.reportsItem()->child(0)->text(0) == "products");
    REQUIRE(tree.reportsItem()->child(1)->text(0) == "zebra");
    REQUIRE(dynamic_cast<WorkspaceTreeItemRawPtr>(tree.reportsItem()->child(1))->document() == first);
}

TEST_CASE("WorkspaceTree theme change swaps light and dark node icons", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    addOneOfEachNode(tree);
    requireIcons(tree, false);  // light until a theme message arrives

    publishTheme(darkTheme());
    requireIcons(tree, true);

    publishTheme(defaultTheme());
    requireIcons(tree, false);
}

TEST_CASE("WorkspaceTree nodes added under dark theme use dark icons", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    publishTheme(darkTheme());
    addOneOfEachNode(tree);

    requireIcons(tree, true);
}

#ifndef DTP_WINDOWS
TEST_CASE("WorkspaceTree - new group editor fits its row", "[WorkspaceTree]") {
    const auto app = createTestApplicationShared();

    for (const char* theme : {":/image/light.qss", ":/image/dark.qss"}) {
        INFO(theme);
        CHECK(applyStyleSheet(*app, theme));
        WorkspaceTree tree;
        tree.resize(300, 300);
        tree.show();
        tree.rootItem()->setExpanded(true);
        tree.addGroup(std::make_shared<FileGroup>("Group A"), true);

        const QLineEdit* editor = tree.viewport()->findChild<QLineEdit*>();
        CHECK(editor != nullptr);
        if (editor == nullptr) continue;
        const QRect row = tree.visualItemRect(tree.groupsItem()->child(0));
        CHECK(editor->geometry().top() == row.top());
        CHECK(editor->geometry().bottom() == row.bottom());
    }
    // Qt keeps the application stylesheet in a static, so it would leak into the next test
    app->setStyleSheet(QString());
}
#endif
