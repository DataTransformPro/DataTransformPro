#include <catch2/catch_test_macros.hpp>

#include <QMainWindow>

#include "../../helper/ApplicationHelper.h"
#include "helper/SubscriptionGuard.h"
#include "../../helper/PreferenceHelper.h"
#include "core/ISubscriber.h"
#include "core/PubSub.h"
#include "model/FileGroup.h"
#include "model/SingleReport.h"
#include "model/Workspace.h"
#include "model/WorkspaceMessage.h"
#include "model/dataframe/DataFrame.h"
#include "model/dataframe/DataFrameMessage.h"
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

// captures every message published while it is subscribed, keyed by typeID - used to
// verify the fire-and-forget PubSub notifications the tree's action slots publish
class MessageCaptureSubscriber : public ISubscriber {
   public:
    std::vector<MessageId> received;
    std::string lastOldName;
    std::string lastNewName;

    void handleMessage(Message* msg) override {
        received.push_back(msg->id());
        if (msg->id() == RenamedWorkspaceMessage::typeID) {
            auto* m = dynamic_cast<RenamedWorkspaceMessage*>(msg);
            if (m == nullptr) return;
            lastOldName = m->oldName();
            lastNewName = m->newName();
        }
    }
};

}  // namespace

TEST_CASE("WorkspaceTree constructor builds the Files, Groups and Reports nodes", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;

    REQUIRE(tree.rootItem() != nullptr);
    REQUIRE(tree.dataFramesItem()->text(0).toStdString() == "Files");
    REQUIRE(tree.groupsItem()->text(0).toStdString() == "Groups");
    REQUIRE(tree.reportsItem()->text(0).toStdString() == "Reports");
    REQUIRE(tree.dataFramesItem()->workSpaceData().nodeId == NODE_DATAFRAME_ALL);
    REQUIRE(tree.groupsItem()->workSpaceData().nodeId == NODE_GROUP_ALL);
    REQUIRE(tree.reportsItem()->workSpaceData().nodeId == NODE_REPORT_ALL);
}

TEST_CASE("WorkspaceTree addDataFrame adds a child node under the Files item", "[WorkspaceTree]") {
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
    SingleReportPtr report = std::make_shared<SingleReport>("nightly summary");

    tree.addReport(report);

    const WorkspaceTreeItemRawPtr reportsNode = tree.reportsItem();
    REQUIRE(reportsNode->childCount() == 1);

    const WorkspaceTreeItemRawPtr child = dynamic_cast<WorkspaceTreeItemRawPtr>(reportsNode->child(0));
    REQUIRE(child != nullptr);
    REQUIRE(child->text(0).toStdString() == "nightly summary");
    REQUIRE(child->workSpaceData().nodeId == NODE_REPORT);
    REQUIRE(child->workSpaceReport() == report);
}

TEST_CASE("WorkspaceTree addDataFrameToGroup adds a dataframe node under a group node", "[WorkspaceTree]") {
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

TEST_CASE("WorkspaceTree addGroup adds a group node together with its existing dataframes", "[WorkspaceTree]") {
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

TEST_CASE("WorkspaceTree setWorkspace names the root node and loads existing groups", "[WorkspaceTree]") {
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

TEST_CASE("WorkspaceTree handleMessage removes the workspace on a WorkspaceDeletedMessage", "[WorkspaceTree]") {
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

TEST_CASE("WorkspaceTree selectTreeItem selects the node matching the given label", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.addDataFrame(makeDataFrame("customers"));
    tree.addDataFrame(makeDataFrame("orders"));

    tree.selectTreeItem("orders");

    const WorkspaceTreeItemRawPtr ordersNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.dataFramesItem()->child(1));
    REQUIRE(ordersNode->text(0).toStdString() == "orders");
    REQUIRE(ordersNode->isSelected());

    const WorkspaceTreeItemRawPtr customersNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.dataFramesItem()->child(0));
    REQUIRE_FALSE(customersNode->isSelected());
}

TEST_CASE("WorkspaceTree renameWorkspace and treeEditComplete rename the workspace and publish a message", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    std::shared_ptr<PubSub> ps = PubSub::instance();
    MessageCaptureSubscriber subscriber;
    SubscriptionGuard guard(ps, {RenamedWorkspaceMessage::typeID}, &subscriber);

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Old Name");
    tree.setWorkspace(ws);

    tree.renameWorkspace();  // marks the root item editable and opens the inline editor
    tree.rootItem()->setText(0, "New Name");
    tree.treeEditComplete(tree.rootItem(), 0);

    REQUIRE(ws->name() == "New Name");
    REQUIRE(subscriber.received.size() == 1);
    REQUIRE(subscriber.lastOldName == "Old Name");
    REQUIRE(subscriber.lastNewName == "New Name");
}

TEST_CASE("WorkspaceTree loadDataFrameAction publishes a LoadNewDataFrameMessage", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    std::shared_ptr<PubSub> ps = PubSub::instance();
    MessageCaptureSubscriber subscriber;
    SubscriptionGuard guard(ps, {LoadNewDataFrameMessage::typeID}, &subscriber);

    WorkspaceTree::loadDataFrameAction();

    REQUIRE(subscriber.received.size() == 1);
    REQUIRE(subscriber.received.at(0) == LoadNewDataFrameMessage::typeID);
}

TEST_CASE("WorkspaceTree createGroupAction adds a new group to the workspace and the tree", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    tree.setWorkspace(ws);

    tree.createGroupAction();

    REQUIRE(ws->groupCount() == 1);
    REQUIRE(tree.groupsItem()->childCount() == 1);
    const WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    REQUIRE(groupNode->text(0).toStdString() == "My Related Files");
}

TEST_CASE("WorkspaceTree renaming a group node via itemChanged updates the underlying FileGroup", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    FileGroupPtr group = std::make_shared<FileGroup>("Group Old Name");
    ws->addFileGroup(group);
    tree.setWorkspace(ws);

    WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    tree.setCurrentItem(groupNode);
    groupNode->setSelected(true);

    tree.renameGroupAction();                 // connects QTreeWidget::itemChanged to groupRenamed
    groupNode->setText(0, "Group New Name");  // fires itemChanged, invoking groupRenamed

    REQUIRE(group->name() == "Group New Name");
}

TEST_CASE("WorkspaceTree deleteGroupAction removes the selected group from the workspace and the tree", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    FileGroupPtr group = std::make_shared<FileGroup>("Group To Delete");
    ws->addFileGroup(group);
    tree.setWorkspace(ws);

    WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    groupNode->setSelected(true);

    tree.deleteGroupAction();

    REQUIRE(ws->groupCount() == 0);
    REQUIRE(tree.groupsItem()->childCount() == 0);
}

TEST_CASE("WorkspaceTree deleteDataFrameAction removes the dataframe from the workspace, the Files node and any groups", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    DataFramePtr df = makeDataFrame("orders");
    ws->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group E");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(df);

    WorkspaceTreeItemRawPtr dfNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.dataFramesItem()->child(0));
    REQUIRE(dfNode != nullptr);
    dfNode->setSelected(true);

    tree.deleteDataFrameAction();

    REQUIRE(ws->getDataFrame(df->id()) == nullptr);
    REQUIRE(tree.dataFramesItem()->childCount() == 0);
    // the dataframe must also be removed from every group node in the tree
    const WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    REQUIRE(groupNode->childCount() == 0);
}

TEST_CASE("WorkspaceTree deleteDataFrameFromGroupAction removes only the group node, not the workspace dataframe", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    DataFramePtr df = makeDataFrame("orders");
    ws->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group F");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.addDataFrame(df);

    WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    REQUIRE(groupNode->childCount() == 1);
    WorkspaceTreeItemRawPtr groupDfNode = dynamic_cast<WorkspaceTreeItemRawPtr>(groupNode->child(0));
    REQUIRE(groupDfNode != nullptr);
    groupDfNode->setSelected(true);

    tree.deleteDataFrameFromGroupAction();

    REQUIRE(groupNode->childCount() == 0);
    REQUIRE(group->dataFrames().empty());
    // untouched: the dataframe still exists at the workspace and Files-node level
    REQUIRE(ws->getDataFrame(df->id()) != nullptr);
    REQUIRE(tree.dataFramesItem()->childCount() == 1);
}

TEST_CASE("WorkspaceTree createTransformAction can be invoked without error", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTree tree;
    tree.createTransformAction();  // currently a no-op - this just guards against a future crash

    REQUIRE(tree.transformsItem() != nullptr);
}

TEST_CASE("WorkspaceTree contextMenu on the workspace node triggers renameWorkspace in test mode", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QMainWindow window;

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    tree.setWorkspace(ws);
    tree.show();
    QApplication::processEvents();

    const QPoint pos = tree.visualItemRect(tree.rootItem()).center();
    tree.contextMenu(pos, &window, true);

    REQUIRE((tree.rootItem()->flags() & Qt::ItemIsEditable) != 0);
    tree.hide();
}

TEST_CASE("WorkspaceTree contextMenu on the Files node triggers loadDataFrameAction in test mode", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    std::shared_ptr<PubSub> ps = PubSub::instance();
    MessageCaptureSubscriber subscriber;
    SubscriptionGuard guard(ps, {LoadNewDataFrameMessage::typeID}, &subscriber);

    QMainWindow window;
    WorkspaceTree tree;
    tree.show();
    QApplication::processEvents();

    const QPoint pos = tree.visualItemRect(tree.dataFramesItem()).center();
    tree.contextMenu(pos, &window, true);

    REQUIRE(subscriber.received.size() == 1);
    tree.hide();
}

TEST_CASE("WorkspaceTree contextMenu on the Groups node triggers createGroupAction in test mode", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QMainWindow window;

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    tree.setWorkspace(ws);
    tree.show();
    QApplication::processEvents();

    const QPoint pos = tree.visualItemRect(tree.groupsItem()).center();
    tree.contextMenu(pos, &window, true);

    REQUIRE(ws->groupCount() == 1);
    REQUIRE(tree.groupsItem()->childCount() == 1);
    tree.hide();
}

TEST_CASE("WorkspaceTree contextMenu on a grouped dataframe node triggers deleteDataFrameFromGroupAction in test mode", "[WorkspaceTree]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();
    QMainWindow window;

    WorkspaceTree tree;
    WorkspacePtr ws = makeWorkspace("Project");
    DataFramePtr df = makeDataFrame("orders");
    ws->addDataFrame(df);
    FileGroupPtr group = std::make_shared<FileGroup>("Group G");
    group->addDataFrame(df);
    ws->addFileGroup(group);
    tree.setWorkspace(ws);
    tree.show();
    QApplication::processEvents();

    WorkspaceTreeItemRawPtr groupNode = dynamic_cast<WorkspaceTreeItemRawPtr>(tree.groupsItem()->child(0));
    REQUIRE(groupNode != nullptr);
    groupNode->setExpanded(true);  // child rows have no visual rect (and can't be hit by itemAt) while collapsed
    QApplication::processEvents();
    WorkspaceTreeItemRawPtr groupDfNode = dynamic_cast<WorkspaceTreeItemRawPtr>(groupNode->child(0));
    REQUIRE(groupDfNode != nullptr);
    groupDfNode->setSelected(true);

    const QPoint pos = tree.visualItemRect(groupDfNode).center();
    tree.contextMenu(pos, &window, true);

    REQUIRE(groupNode->childCount() == 0);
    REQUIRE(group->dataFrames().empty());
    tree.hide();
}
