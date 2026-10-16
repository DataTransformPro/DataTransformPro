#include <catch2/catch_test_macros.hpp>

#include <QTreeWidget>

#include "helper/ApplicationHelper.h"
#include "qt/tree/WorkspaceTreeItem.h"

using namespace dtp;

TEST_CASE("WorkspaceTreeItem disableDrag clears only the drag flag", "[WorkspaceTreeItem]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTreeItem item;
    REQUIRE((item.flags() & Qt::ItemIsDragEnabled) != 0);  // QTreeWidgetItem enables drag by default
    const Qt::ItemFlags dropFlagBefore = item.flags() & Qt::ItemIsDropEnabled;

    item.disableDrag();

    REQUIRE((item.flags() & Qt::ItemIsDragEnabled) == 0);
    REQUIRE((item.flags() & Qt::ItemIsDropEnabled) == dropFlagBefore);  // unrelated flags untouched
}

TEST_CASE("WorkspaceTreeItem setWorkspaceData/workSpaceData round trip the node id and object id", "[WorkspaceTreeItem]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTreeItem item;
    item.setWorkspaceData(101, "df-42");

    const WorkspaceTreeData data = item.workSpaceData();
    REQUIRE(data.nodeId == 101);
    REQUIRE(data.itemObjectId == "df-42");
}

TEST_CASE("WorkspaceTreeItem setWorkspaceReport/report round trip the report and its dataframe id", "[WorkspaceTreeItem]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTreeItem item;
    TextDocumentPtr report = std::make_shared<QTextDocument>("nightly summary");

    item.setWorkspaceDocument(251, "df-42", report);

    REQUIRE(item.document() == report);
    const WorkspaceTreeData data = item.workSpaceData();
    REQUIRE(data.nodeId == 251);
    REQUIRE(item.dataFrameId() == "df-42");
    REQUIRE_FALSE(data.itemObjectId.empty());
    REQUIRE(data.itemObjectId != "df-42");  // each report node gets its own id
}

TEST_CASE("WorkspaceTreeItem constructed with a parent item is added as its child", "[WorkspaceTreeItem]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    WorkspaceTreeItem parent;
    auto* child = new WorkspaceTreeItem(&parent, 0);  // QTreeWidgetItem takes ownership of raw children

    REQUIRE(parent.childCount() == 1);
    REQUIRE(parent.child(0) == child);
    REQUIRE(child->parent() == &parent);
}

TEST_CASE("WorkspaceTreeItem constructed with a tree view is added as a top-level item", "[WorkspaceTreeItem]") {
    std::shared_ptr<QApplication> app = createTestApplicationShared();

    QTreeWidget tree;
    auto* topLevel = new WorkspaceTreeItem(&tree, 0);  // QTreeWidget takes ownership of raw top-level items

    REQUIRE(tree.topLevelItemCount() == 1);
    REQUIRE(tree.topLevelItem(0) == topLevel);
}
